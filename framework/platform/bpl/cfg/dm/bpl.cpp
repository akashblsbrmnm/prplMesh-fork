/* SPDX-License-Identifier: BSD-2-Clause-Patent
 *
 * SPDX-FileCopyrightText: 2022 the prplMesh contributors (see AUTHORS.md)
 *
 * This code is subject to the terms of the BSD+Patent license.
 * See LICENSE file for more details.
 */

#include <bpl/bpl.h>
#include <memory>

#include <mapf/common/logger.h>

#include "../bpl_config_backend.h"
#include "../bpl_config_service.h"
#include "bpl_amb_ptr.h"
#include "bpl_cfg_pwhm.h"

//////////////////////////////////////////////////////////////////////////////
/////////////////////////////// Implementation ///////////////////////////////
//////////////////////////////////////////////////////////////////////////////

namespace beerocks {
namespace bpl {

beerocks::wbapi::AmbiorixClient m_direct_cl;
beerocks::wbapi::AmbiorixClient m_common_cl;
beerocks::wbapi::AmbiorixClient &m_ambiorix_cl      = m_direct_cl;
beerocks::wbapi::AmbiorixClient &m_ambiorix_cl_ubus = m_common_cl;

class BplConfigBackendDm : public BplConfigBackend {
public:
    int init() override
    {
        LOG_IF(!m_common_cl.connect(AMBIORIX_WBAPI_BACKEND_PATH, AMBIORIX_WBAPI_BUS_URI), WARNING)
            << "Unable to connect to WBAPI ubus backend, external non-pwhm DM reads may fail";

        LOG_IF(!m_direct_cl.connect(AMBIORIX_USP_BACKEND_PATH, AMBIORIX_PWHM_USP_BACKEND_URI),
               FATAL)
            << "Unable to connect to direct socket backend";
        return RETURN_OK;
    }

    void shutdown() override
    {
        if (amb_ptr) {
            amb_ptr.reset();
        }
    }

    wbapi::AmbiorixClient *direct_client() override { return &m_direct_cl; }
    wbapi::AmbiorixClient *common_client() override { return &m_common_cl; }
    std::shared_ptr<nbapi::Ambiorix> nbapi_dm() override { return amb_ptr; }
};

int bpl_init()
{
    auto &cfg_service = BplConfigService::instance();
    cfg_service.set_backend(std::make_unique<BplConfigBackendDm>());
    return cfg_service.init();
}

void bpl_close() { BplConfigService::instance().shutdown(); }

} // namespace bpl
} // namespace beerocks
