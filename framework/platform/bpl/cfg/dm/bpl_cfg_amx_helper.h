/* SPDX-License-Identifier: BSD-2-Clause-Patent
 *
 * SPDX-FileCopyrightText: 2025 the prplMesh contributors (see AUTHORS.md)
 *
 * This code is subject to the terms of the BSD+Patent license.
 * See LICENSE file for more details.
 */

#ifndef _BPL_CFG_AMX_HELPER_H_
#define _BPL_CFG_AMX_HELPER_H_

#include <string>

#include <mapf/common/logger.h>

#include "../bpl_config_service.h"
#include "ambiorix.h"
#include "ambiorix_client.h"
#include "ambiorix_variant.h"

namespace beerocks {
namespace bpl {

constexpr const char *CONTROLLER_CONFIG_PATH = CONTROLLER_ROOT_DM ".Configuration";
constexpr const char *AGENT_CONFIG_PATH      = AGENT_ROOT_DM ".Configuration";

template <typename T>
bool read_config_param_via_common_bus(const std::string &object_path, const std::string &name,
                                      T &value)
{
    auto *client = BplConfigService::instance().common_client();
    if (!client) {
        return false;
    }

    std::string path = object_path;
    if (!path.empty() && path.back() != '.') {
        path.push_back('.');
    }

    auto obj = client->get_object(path);
    if (!obj) {
        return false;
    }

    return obj->read_child(value, name);
}

template <typename T>
bool set_config_param_via_common_bus(const std::string &object_path, const std::string &name,
                                     const T &value)
{
    auto *client = BplConfigService::instance().common_client();
    if (!client) {
        return false;
    }

    std::string path = object_path;
    if (!path.empty() && path.back() != '.') {
        path.push_back('.');
    }

    wbapi::AmbiorixVariant update_obj(AMXC_VAR_ID_HTABLE);
    if (!update_obj.add_child(name, value)) {
        return false;
    }

    return client->update_object(path, update_obj);
}

template <typename T> bool set_controller_config_param(const std::string &name, const T &value)
{
    auto dm = BplConfigService::instance().nbapi_dm();
    if (dm && dm->set(CONTROLLER_CONFIG_PATH, name, value)) {
        return true;
    }

    // Cross-process write path: if local NBAPI DM is unavailable OR does not expose this object,
    // write via common WBAPI bus.
    if (set_config_param_via_common_bus(CONTROLLER_CONFIG_PATH, name, value)) {
        return true;
    }

    MAPF_ERR("set_controller_config_param: " + name +
             " | neither local NBAPI DM nor common WBAPI DM is available");
    return false;
}

template <typename T> bool set_agent_config_param(const std::string &name, const T &value)
{
    auto dm = BplConfigService::instance().nbapi_dm();
    if (dm && dm->set(AGENT_CONFIG_PATH, name, value)) {
        return true;
    }

    // Cross-process write path: if local NBAPI DM is unavailable OR does not expose this object,
    // write via common WBAPI bus.
    if (set_config_param_via_common_bus(AGENT_CONFIG_PATH, name, value)) {
        return true;
    }

    MAPF_ERR("set_agent_config_param: " + name +
             " | neither local NBAPI DM nor common WBAPI DM is available");
    return false;
}

template <typename T> bool read_controller_config_param(const std::string &name, T &value)
{
    auto dm = BplConfigService::instance().nbapi_dm();
    if (dm && dm->read_param(CONTROLLER_CONFIG_PATH, name, &value)) {
        return true;
    }

    // Cross-process read path: if local NBAPI DM is unavailable OR does not expose this object,
    // read via common WBAPI bus.
    if (read_config_param_via_common_bus(CONTROLLER_CONFIG_PATH, name, value)) {
        return true;
    }

    MAPF_ERR("read_controller_config_param: " + name +
             " | neither local NBAPI DM nor common WBAPI DM is available");
    return false;
}

template <typename T> bool read_agent_config_param(const std::string &name, T &value)
{
    auto dm = BplConfigService::instance().nbapi_dm();
    if (dm && dm->read_param(AGENT_CONFIG_PATH, name, &value)) {
        return true;
    }

    // Cross-process read path: if local NBAPI DM is unavailable OR does not expose this object,
    // read via common WBAPI bus.
    if (read_config_param_via_common_bus(AGENT_CONFIG_PATH, name, value)) {
        return true;
    }

    MAPF_ERR("read_agent_config_param: " + name +
             " | neither local NBAPI DM nor common WBAPI DM is available");
    return false;
}

} // namespace bpl
} // namespace beerocks

#endif // _BPL_CFG_AMX_HELPER_H_
