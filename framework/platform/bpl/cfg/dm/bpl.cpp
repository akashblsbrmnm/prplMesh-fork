/* SPDX-License-Identifier: BSD-2-Clause-Patent
 *
 * SPDX-FileCopyrightText: 2022 the prplMesh contributors (see AUTHORS.md)
 *
 * This code is subject to the terms of the BSD+Patent license.
 * See LICENSE file for more details.
 */

#include <bpl/bpl.h>
#include <cstdlib>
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

beerocks::wbapi::AmbiorixClient m_ambiorix_cl;
beerocks::wbapi::AmbiorixClient m_ambiorix_cl_ubus;

void m_ambiorix_cl_destructor() { m_ambiorix_cl.~AmbiorixClient(); }
void m_ambiorix_cl_ubus_destructor() { m_ambiorix_cl_ubus.~AmbiorixClient(); }

class BplConfigBackendDm : public BplConfigBackend {
public:
    int init() override
    {
        LOG_IF(!m_ambiorix_cl.connect(AMBIORIX_USP_BACKEND_PATH, AMBIORIX_PWHM_USP_BACKEND_URI),
               FATAL)
            << "Unable to connect to the ambiorix backend!";

        // Keep a separate ubus connection for non-pwhm external DMs (for example DeviceInfo/PM).
        LOG_IF(!m_ambiorix_cl_ubus.connect(AMBIORIX_WBAPI_BACKEND_PATH, AMBIORIX_WBAPI_BUS_URI),
               WARNING)
            << "Unable to connect to WBAPI ubus backend, external non-pwhm DM reads may fail";

        std::atexit(m_ambiorix_cl_destructor);
        std::atexit(m_ambiorix_cl_ubus_destructor);
        return RETURN_OK;
    }

    void shutdown() override
    {
        if (amb_ptr) {
            amb_ptr.reset();
        }
    }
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
