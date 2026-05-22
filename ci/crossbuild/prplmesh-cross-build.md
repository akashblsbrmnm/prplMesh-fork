# prplMesh cross build



## Goals

1. cost reasonable building time, typically less than 1 hour on runner with 4 threads
2. require minimal gitlab ci executor setting, ideally works on gitlab instance runner
3. be possible for developers to run locally using docker
4. be capable of specifying prplOS revision per cross building job on ci web interface

## Design

The basic idea is: treat the cross build as a prplOS building job, instead of a prplMesh one. Based on that, overwrite prplMesh revision in prplOS when build. refer to: [CONFIG_SRC_TREE_OVERRIDE](https://openwrt.org/docs/guide-developer/packages#config_src_tree_override)

To accelerate the building, ccache, download cache, and host tool cache are used. These three caching mechanism are "safe" in ci usage:

1.  ccache are on translation unit level, it will not be affected by openwrt component/feed manipulation
2. download cache is only a tarball of the source code with revision information, it can only goes wrong when "bizzare" operation happened on source, i.e. create then delete then re-create git tag
3. host tools merely change, assume the runner is Linux/X86_64, and host environment is fully controller by the dockerfile, and the tools/ directory merely change

Caching costs hardware disk volume, to make it work on runner which does provide extra hardware disk volume, a macro is required to indicate the runner supports caching

Caching costs hardware disk volume, and will gradually increase especially the download caching, a ci level "cron" job is needed to control the maximal usage of hardware disk, also a ci variable is provided to dump the cache

Other accelerating solutions, such as exporting SDK, exporting toolchains, or rootfs archiving ipks, are either too complicated or not that stable. Actually we are trying to use exactly what openwrt is using in their ci pipelines, not creating/exploring some new solutions.



## Usages

### set up a cross build runner

nothing special is needed, just follow the guide line of gitlab to create a docker executor and bind to prplMesh project

refer to: [docker executor](https://docs.gitlab.com/runner/executors/docker/)

### set up a cross build runner with caching enabled

on top of setting up a docker executor, add following lines to `/etc/gitlab-runner/config.toml`

```
[[runners]]
  environment = ["RUNNER_CACHE_ENABLED=yes"]
  [runners.docker]
    volumes = [
      "htcache:/htcache",
      "dlcache:/dlcache",
      "ccache:/ccache"
    ]

```

`htcache` costs around 200MB, `dlcache` costs digits to dozens of GB and increase gradually, `ccache` costs 20GB maximal in absence of specific settings

for a given runner, it is possible to select using part of the three caching methods

### use your own building server

the project has limited building capacity, normally job needs to wait in the queue

if the developer do not want to wait for the queuing, then connecting own building server to the project is beneficial

to achieve that, first step is to "set up a cross build runner" with or without caching. then set the tag for that runner, i.e. `mike-private-runner-do-no-occupy`. then use that tag in your branch/mr

```
cross-build-for-mozart:
  tags:
    - mike-private-runner-do-no-occupy
```



## Traps

1. host tools, as the name suggests, depend on host environment, which in our case is the docker container. do not re-use host tools across environments, other wise python version problem is highly likely to be hit
2. using source override, the actually source is replaced with local one. but due to the component level meta data being untouched, the displayed component version will misleading
3. do not manually create the docker volumes, let the gitlab-runner create it instead. otherwise manual `chown` is required to grant write permission to gitlab-runner



## TODO

1. use gitlab ci cache, to get fully rid of runner settings, and also fork-able, scalable
2. re-write the correct component revision
3. make the script working locally, for developers daily usage