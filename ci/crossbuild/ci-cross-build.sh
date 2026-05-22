#!/bin/bash -e

prplos="${ENV_PRPLOS_DIR:-/home/builder/prplos}"
prplmesh="${CI_PROJECT_DIR}"
prplosrepo="https://gitlab.com/prpl-foundation/prplos/prplos.git"
prploscommit="${ENV_PRPLOS_COMMIT:-5e7283d5ae5f4fd10e6206326c62d919de9b8eea}"
declare -rA boards=(
  [freedom]="supported"
  [ospv2]="supported"
  [mozart]="supported"
)
declare -rA systems=(
  [freedom]="qca_ipq95xx"
  [ospv2]="mxl_x86_osp_tb341_v2"
  [mozart]="mtk_filogic"
)
target="${ENV_BOARD_TARGET:-unkown}"
if [ "${boards["${target}"]}x" == "x" ]; then
  echo "target ${target} not supported or not defined"
  exit 1
fi

pwd

# todo: extend to branch/tag
function ci_clone_prplos() {
  rm -rf "${prplos}" || true
  git clone "${prplosrepo}" --depth 1 --single-branch "${prplos}"
  git -C "${prplos}" fetch origin "${prploscommit}" --depth 1
  git -C "${prplos}" checkout "${prploscommit}"
  echo "ci checked out prplos ${prploscommit}"
  return 0
}

function ci_inject_profiles() {
  content=$(cat <<EOF
---
Description: Configure basic configs

diffconfig: |
  CONFIG_BUILD_LOG=y
  CONFIG_BUILD_LOG_DIR="logs"
  CONFIG_SRC_TREE_OVERRIDE=y
EOF
)
  printf '%s\n' "${content}" > "${prplos}/profiles/cibasic.yml"
  echo "ci injected basic profile into prplos"

  if [ "${RUNNER_CACHE_ENABLED}x" == "x" ]; then
    return 0
  fi

  content=$(cat <<EOF
---
Description: Configure to use download cache, ccache, host tools cache

diffconfig: |
  CONFIG_DEVEL=y
  CONFIG_AUTOREMOVE=y
  CONFIG_DOWNLOAD_FOLDER="/dlcache"
  CONFIG_CCACHE=y
  CONFIG_CCACHE_DIR="/ccache/${target}"
EOF
)
  printf '%s\n' "${content}" > "${prplos}/profiles/cicache.yml"

  echo "ci injected cache profile into prplos"

  return 0
}

function ci_generate_config() {
  pushd "${prplos}"
  declare -rA profiles=(
    [freedom]="qca_ipq95xx prpl cellular security thread cibasic"
    [ospv2]="mxl_x86_osp_tb341_v2 mxl_wlan_hostap_ng_wav700 prpl cellular security thread cibasic"
    [mozart]="mtk_filogic prpl security cibasic"
  )

  touse="${profiles["${target}"]}"
  if [ "${touse}x" == "x" ]; then
    echo "target ${target} is not supported"
    exit 1
  fi

  if [ "${RUNNER_CACHE_ENABLED}x" != "x" ]; then
    touse+=" cicache"
  fi

  echo "the profiles to be used: ${touse}"
  echo "${touse}" | xargs scripts/gen_config.py
  echo "config generated"

  mkdir -p files/etc/
  touch files/etc/prplwrt-version
{
  printf '%s=%s\n' "OPENWRT_REPOSITORY" "$OPENWRT_REPOSITORY"
  printf '%s=%s\n' "OPENWRT_VERSION" "${prploscommit}"
  printf '%s=%s\n' "OPENWRT_TOOLCHAIN_VERSION" "${prploscommit}"
} >> files/etc/prplwrt-version
  read -r -a arr <<< "${touse}"
  for profile in "${arr[@]}" ; do
    printf "\nProfile %s:\n" "${profile}" >> files/etc/prplwrt-version
    cat "profiles/${profile}.yml" >> files/etc/prplwrt-version
  done

  touch prplmesh.buildinfo
  system="${systems["${target}"]}"
{
  printf '%s=%s\n' "TARGET_SYSTEM" "${system}"
  printf '%s=%s\n' "OPENWRT_VERSION" "${prploscommit}"
  printf '%s=%s\n' "OPENWRT_TOOLCHAIN_VERSION" "${prploscommit}"
  printf '%s=%s\n' "PRPLMESH_VERSION" "${CI_COMMIT_SHA}"
} >> prplmesh.buildinfo
  popd

  return 0
}

function ci_overwrite_src() {
  (cd "${prplos}"; ln -s "${prplmesh}/.git" feeds/feed_prplmesh/services/prplmesh/git-src)
  echo "ci overwrote package prplmesh to use local source"
  # this part requires prior knowledge of where is the component and how it is defined, not adaptable
  # if "false" commit id is tolerable, then we do not need this
  (cd "${prplos}"; sed -i "s/^PKG_SOURCE_VERSION:=.*/PKG_SOURCE_VERSION:=${CI_COMMIT_SHA}/" feeds/feed_prplmesh/services/prplmesh/Makefile )
  return 0
}

function ci_try_reuse_hosttools() {
  if [ "${RUNNER_CACHE_ENABLED}x" == "x" ]; then
    return 0
  fi

  os="$(uname -s | tr '[:upper:]' '[:lower:]')"
  arch="$(uname -m)"
  rev="$(git -C "${prplos}" log -1 --pretty=format:"%h" -- tools/)"
  tools="htools-${os}-${arch}-${rev}.tar"
  if [ -r "/htcache/${tools}" ]; then
    (cd "${prplos}"; scripts/ext-tools.sh --tools "/htcache/${tools}")
    echo "ci reused ${tools}"
  fi
  return 0
}

function ci_try_pack_hosttools() {
  if [ "${RUNNER_CACHE_ENABLED}x" == "x" ]; then
    return 0
  fi

  os="$(uname -s | tr '[:upper:]' '[:lower:]')"
  arch="$(uname -m)"
  rev="$(git -C "${prplos}" log -1 --pretty=format:"%h" -- tools/)"
  tools="htools-${os}-${arch}-${rev}.tar"

  if [ -r "/htcache/${tools}" ]; then
    return 0
  fi

  (cd "${prplos}"; tar -cf "/htcache/${tools}" staging_dir/host build_dir/host)
  echo "ci packed ${tools}"
  return 0
}

function ci_build() {
  pushd "${prplos}"
  export CCACHE_DIR="/ccache/${target}"
  export CCACHE_CONFIGPATH2="/ccache/${target}/ccache.conf"
  rm "${CCACHE_CONFIGPATH2}" || true
  touch "${CCACHE_CONFIGPATH2}"
{
  printf "compiler_type=gcc"
  printf "depend_mode=true"
  printf "sloppiness=file_macro,locale,time_macros,include_file_ctime,include_file_mtime"
} >> "${CCACHE_CONFIGPATH2}"

  time make -j "$(nproc)" tools/install
  time make -j "$(nproc)" download
  time make -j "$(nproc)" toolchain/install
  time make -j "$(nproc)" world
  staging_dir/host/bin/ccache -vv --show-stats || true
  staging_dir/host/bin/ccache --zero-stats || true

  popd
}

function main() {
  ci_clone_prplos
  ci_inject_profiles
  ci_try_reuse_hosttools
  ci_generate_config
  ci_overwrite_src
  ci_build
  ci_try_pack_hosttools
}

main "$@"

