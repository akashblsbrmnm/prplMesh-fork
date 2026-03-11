/* SPDX-License-Identifier: BSD-2-Clause-Patent
 *
 * SPDX-FileCopyrightText: 2026 the prplMesh contributors (see AUTHORS.md)
 *
 * This code is subject to the terms of the BSD+Patent license.
 * See LICENSE file for more details.
 */

#ifndef _BPL_CONFIG_BACKEND_H_
#define _BPL_CONFIG_BACKEND_H_

namespace beerocks {
namespace bpl {

class BplConfigBackend {
public:
    virtual ~BplConfigBackend() = default;
    virtual int init()          = 0;
    virtual void shutdown()     = 0;
};

} // namespace bpl
} // namespace beerocks

#endif // _BPL_CONFIG_BACKEND_H_

