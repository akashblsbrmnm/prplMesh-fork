/* SPDX-License-Identifier: BSD-2-Clause-Patent
 *
 * SPDX-FileCopyrightText: 2026 the prplMesh contributors (see AUTHORS.md)
 *
 * This code is subject to the terms of the BSD+Patent license.
 * See LICENSE file for more details.
 */

#ifndef _BPL_CONFIG_BACKEND_H_
#define _BPL_CONFIG_BACKEND_H_

#include <memory>

namespace beerocks {
namespace nbapi {
class Ambiorix;
}
namespace wbapi {
class AmbiorixClient;
}
} // namespace beerocks

namespace beerocks {
namespace bpl {

class BplConfigBackend {
public:
    virtual ~BplConfigBackend() = default;
    virtual int init()          = 0;
    virtual void shutdown()     = 0;

    virtual wbapi::AmbiorixClient *direct_client() { return nullptr; }
    virtual wbapi::AmbiorixClient *common_client() { return nullptr; }
    virtual std::shared_ptr<nbapi::Ambiorix> nbapi_dm() { return {}; }
};

} // namespace bpl
} // namespace beerocks

#endif // _BPL_CONFIG_BACKEND_H_
