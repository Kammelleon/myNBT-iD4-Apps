// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// diagnostic registry, link and reply callbacks
#include "platform/most-dsi/tunnel/transport/transport.h"

namespace nbt {
namespace tunnel {

void Transport::registry(uint32_t id, const uint8_t* data, uint32_t len, void* self) {
    if (id != most::kAttrRegistry || !data || len < 4 || (len - 4) % 4 ||
        most::rdLe32(data) != (len - 4) / 4) return;

    Transport& t = *static_cast<Transport*>(self);
    Guard guard(t.mutex_);
    uint16_t address = 0;
    for (uint32_t i = 4; i < len; i += 4) {
        if (most::rdLe16(data + i + 2) != kKey) continue;
        const uint16_t candidate = most::rdLe16(data + i);
        if (!candidate) continue;
        if (candidate == 0xFFFF || (address && candidate != address)) {
            t.lost_ = true;
            return;
        }
        address = candidate;
    }
    if (t.target_ && t.target_ != address) t.lost_ = true;
    else t.target_ = address;
}

void Transport::link(most::LinkState state, void* self) {
    Transport& t = *static_cast<Transport*>(self);
    Guard guard(t.mutex_);
    if (state == most::kUp) t.seen_up_ = true;
    else if (t.seen_up_ || state == most::kRefused) t.lost_ = true;
}

void Transport::receive(const most::View& frame, void* self) {
    const long long now_ms = monotonicMs();
    Transport& t = *static_cast<Transport*>(self);
    Guard guard(t.mutex_);
    if (t.outstanding_ && t.began_ && !t.lost_ && !t.halted_) t.flight_.receive(frame, now_ms);
}

}
}
