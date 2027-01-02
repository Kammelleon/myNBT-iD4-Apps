// SPDX-License-Identifier: GPL-3.0-only
// asks the engine control unit for a filter regeneration: the checks, one write and the read-back
#ifndef APPS_PARTICULATE_FILTER_REQUEST_OPERATION_HPP
#define APPS_PARTICULATE_FILTER_REQUEST_OPERATION_HPP
#include "platform/idrive/page_runtime.hpp"
#include "platform/unit-tunnel/unit-tunnel.hpp"
#include <string>

namespace particulate_request {
struct Link {
    virtual unit_tunnel::Answer ask(const unit_tunnel::Question&, uint64_t until_ms, unit_tunnel::Permit) = 0;

protected:
    ~Link() {}
};

// done, unconfirmed, unsupported, no-answer, late, cancelled, refused-XX or blocked-<why>
std::string run(Link& link, uint64_t until_ms, unit_tunnel::Permit wanted);
}
#endif
