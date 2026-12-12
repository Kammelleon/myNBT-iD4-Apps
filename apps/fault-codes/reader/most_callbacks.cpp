// SPDX-License-Identifier: GPL-3.0-only
// correlate MOST events and preserve a truncated segmented reply
#include "apps/fault-codes/reader/most_transport.hpp"

namespace faults {

void Tunnel::registry(uint32_t id, const uint8_t* p, uint32_t size, void* self) {
    if (id != most::kAttrRegistry) return;
    Tunnel& t = *static_cast<Tunnel*>(self);
    Guard guard(t.lock_);
    if (!registryTarget(p, size, t.target_)) t.broken_ = true;
}

void Tunnel::link(most::LinkState state, void* self) {
    Tunnel& t = *static_cast<Tunnel*>(self);
    Guard guard(t.lock_);
    if (state == most::kRegistering && !t.ready_) return;
    if (state != most::kUp || t.ready_) { t.broken_ = true; return; }
    t.device_ = t.client_.deviceId();
    t.ready_ = t.device_ != 0;
    if (!t.ready_) t.broken_ = true;
}

void Tunnel::accept(const Reply& reply, Millis at_ms) {
    reply_ = reply;
    if (!window_.advance(reply, at_ms)) finished_ = true;
}

void Tunnel::receive(const most::View& m, most::MsgClass kind, void* self) {
    if (kind == most::kTxStatus) return;
    Tunnel& t = *static_cast<Tunnel*>(self);
    Guard guard(t.lock_);
    const Millis at_ms = nowMs();
    if (!t.active_ || t.dispatch_ || t.broken_ || t.finished_ || at_ms >= t.window_.due() ||
        !matches(m, t.target_, t.device_)) return;

    if (kind == most::kNormal || kind == most::kNoInfo) {
        if (t.fragments_.active()) t.accept(t.fragments_.decode(t.request_, false), at_ms);
        else t.accept(decodeTunnel(t.request_, m.data, m.len, true), at_ms);
        return;
    }
    const bool appended = t.fragments_.add(m, kind);
    if (!appended || kind == most::kSegLast) {
        t.accept(t.fragments_.decode(t.request_, appended), at_ms);
        t.fragments_.reset();
    }
}

}
