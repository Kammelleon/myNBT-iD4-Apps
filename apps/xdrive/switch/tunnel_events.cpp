// SPDX-License-Identifier: GPL-3.0-only
// what the MOST client reports: the tunnel's address, the link and the answers
#include "apps/xdrive/switch/tunnel.hpp"
#include "platform/idrive/page_runtime.hpp"
#include <algorithm>

namespace xdrive {
namespace most = nbt::most;
using page_runtime::now_ms;

void Tunnel::registry(uint32_t id, const uint8_t* bytes, uint32_t size, void* self) {
    if (id != most::kAttrRegistry) return;
    Tunnel& t = *static_cast<Tunnel*>(self);
    Guard guard(t.lock_);
    if (!findTunnel(bytes, size, t.target_)) t.broken_ = true;
    pthread_cond_broadcast(&t.changed_);
}

void Tunnel::link(most::LinkState state, void* self) {
    Tunnel& t = *static_cast<Tunnel*>(self);
    Guard guard(t.lock_);
    if (state == most::kRegistering && !t.up_) return;
    if (state != most::kUp || t.up_) t.broken_ = true;
    else t.device_ = t.client_.deviceId();
    t.up_ = t.device_ != 0;
    if (!t.up_) t.broken_ = true;
    pthread_cond_broadcast(&t.changed_);
}

void Tunnel::receive(const most::View& message, void* self) {
    Tunnel& t = *static_cast<Tunnel*>(self);
    Guard guard(t.lock_);
    if ((t.phase_ != sending && t.phase_ != sent) || t.answer_.state != silent || now_ms() >= t.due_ms_ ||
        !fromTunnel(message, t.target_, t.device_)) return;
    const Answer answer = decode(t.question_, message.data, message.len);
    if (answer.state == stray) return;
    // the unit asks for more time: it has the question, so nothing is sent again
    if (answer.state == pending) t.due_ms_ = std::min(t.until_ms_, t.started_ms_ + pending_ms);
    else t.settle(answer);
}
}
