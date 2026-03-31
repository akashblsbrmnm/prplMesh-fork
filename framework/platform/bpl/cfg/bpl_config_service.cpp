/* SPDX-License-Identifier: BSD-2-Clause-Patent
 *
 * SPDX-FileCopyrightText: 2026 the prplMesh contributors (see AUTHORS.md)
 *
 * This code is subject to the terms of the BSD+Patent license.
 * See LICENSE file for more details.
 */

#include "bpl_config_service.h"
#include "bpl_config_backend.h"

namespace beerocks {
namespace bpl {

BplConfigService &BplConfigService::instance()
{
    static BplConfigService s_instance;
    return s_instance;
}

void BplConfigService::set_backend(std::unique_ptr<BplConfigBackend> backend)
{
    m_backend = std::move(backend);
}

int BplConfigService::init()
{
    if (m_initialized) {
        return 0;
    }
    if (!m_backend) {
        return -1;
    }

    auto ret = m_backend->init();
    if (ret == 0) {
        m_initialized = true;
    }
    return ret;
}

void BplConfigService::shutdown()
{
    if (!m_initialized || !m_backend) {
        return;
    }

    m_backend->shutdown();
    m_initialized = false;
}

wbapi::AmbiorixClient *BplConfigService::direct_client()
{
    if (!m_backend) {
        return nullptr;
    }
    return m_backend->direct_client();
}

wbapi::AmbiorixClient *BplConfigService::common_client()
{
    if (!m_backend) {
        return nullptr;
    }
    return m_backend->common_client();
}

std::shared_ptr<nbapi::Ambiorix> BplConfigService::nbapi_dm()
{
    if (!m_backend) {
        return {};
    }
    return m_backend->nbapi_dm();
}

} // namespace bpl
} // namespace beerocks
