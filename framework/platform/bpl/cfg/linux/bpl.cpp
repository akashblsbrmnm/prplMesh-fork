/* SPDX-License-Identifier: BSD-2-Clause-Patent
 *
 * SPDX-FileCopyrightText: 2019-2020 the prplMesh contributors (see AUTHORS.md)
 *
 * This code is subject to the terms of the BSD+Patent license.
 * See LICENSE file for more details.
 */

#include <bpl/bpl.h>
#include <memory>

#include <mapf/common/logger.h>

#include "../bpl_config_backend.h"
#include "../bpl_config_service.h"

//////////////////////////////////////////////////////////////////////////////
/////////////////////////////// Implementation ///////////////////////////////
//////////////////////////////////////////////////////////////////////////////

namespace beerocks {
namespace bpl {

class BplConfigBackendLinux : public BplConfigBackend {
public:
    int init() override
    {
        // Linux backend does not expose DM/WBAPI clients.
        return 0;
    }

    void shutdown() override
    {
        // Do nothing
    }

    wbapi::AmbiorixClient *direct_client() override { return nullptr; }
    wbapi::AmbiorixClient *common_client() override { return nullptr; }
    std::shared_ptr<nbapi::Ambiorix> nbapi_dm() override { return {}; }
};

int bpl_init()
{
    auto &cfg_service = BplConfigService::instance();
    cfg_service.set_backend(std::make_unique<BplConfigBackendLinux>());
    return cfg_service.init();
}

void bpl_close() { BplConfigService::instance().shutdown(); }

} // namespace bpl
} // namespace beerocks
