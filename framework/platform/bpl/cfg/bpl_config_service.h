/* SPDX-License-Identifier: BSD-2-Clause-Patent
 *
 * SPDX-FileCopyrightText: 2026 the prplMesh contributors (see AUTHORS.md)
 *
 * This code is subject to the terms of the BSD+Patent license.
 * See LICENSE file for more details.
 */

#ifndef _BPL_CONFIG_SERVICE_H_
#define _BPL_CONFIG_SERVICE_H_

#include <memory>

namespace beerocks {
namespace bpl {

class BplConfigBackend;

class BplConfigService {
public:
    static BplConfigService &instance();

    void set_backend(std::unique_ptr<BplConfigBackend> backend);
    int init();
    void shutdown();

private:
    std::unique_ptr<BplConfigBackend> m_backend;
    bool m_initialized = false;
};

} // namespace bpl
} // namespace beerocks

#endif // _BPL_CONFIG_SERVICE_H_

