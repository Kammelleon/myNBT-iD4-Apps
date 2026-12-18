// SPDX-License-Identifier: GPL-3.0-only
// MOST registration, the tunnel's address and the request and reply of one read
#include "apps/fault-codes/reader/tunnel.hpp"
#include "apps/fault-codes/reader/clock.hpp"
#include <unistd.h>

namespace faults {
namespace most = nbt::most;
namespace {

struct Guard {
    pthread_mutex_t& lock;
    explicit Guard(pthread_mutex_t& mutex) : lock(mutex) { pthread_mutex_lock(&lock); }
    ~Guard() { pthread_mutex_unlock(&lock); }
};

}

Tunnel::Tunnel() : target_(0), seen_up_(false), lost_(false) { pthread_mutex_init(&lock_, NULL); }

bool Tunnel::start() {
    return most_.setInfoTap(&registry, this) && most_.addDevCtrl(kKey) && most_.addLinkListener(&link, this) &&
           most_.addRoute(kBlock, kInstance, kFunction, most::kAny, &receive, this) && most_.start("NBTPROJ_FAULTS");
}

bool Tunnel::lost() {
    Guard guard(lock_);
    const most::LinkState state = most_.state();
    return lost_ || state == most::kRefused || (seen_up_ && state != most::kUp);
}

unsigned Tunnel::target() {
    Guard guard(lock_);
    return target_;
}

// the registry lists every function block with its address; a tunnel at two addresses is not used
void Tunnel::registry(uint32_t id, const uint8_t* p, uint32_t len, void* self) {
    if (id != most::kAttrRegistry || len < 4) return;
    const unsigned count = most::rdLe32(p);
    if (count > (len - 4) / 4) return;
    unsigned address = 0;
    bool ambiguous = false;
    for (unsigned i = 0; i < count; ++i) {
        const uint8_t* entry = p + 4 + 4 * i;
        const unsigned candidate = most::rdLe16(entry);
        if (most::rdLe16(entry + 2) != kKey || !candidate) continue;
        ambiguous = ambiguous || (address && candidate != address);
        address = candidate;
    }
    Tunnel& t = *static_cast<Tunnel*>(self);
    Guard guard(t.lock_);
    if (ambiguous || (address && t.target_ && t.target_ != address)) t.lost_ = true;
    else if (address) t.target_ = address;
}

void Tunnel::link(most::LinkState state, void* self) {
    Tunnel& t = *static_cast<Tunnel*>(self);
    Guard guard(t.lock_);
    if (state == most::kUp) t.seen_up_ = true;
    else if (t.seen_up_ || state == most::kRefused) t.lost_ = true;
}

void Tunnel::receive(const most::View& m, void* self) {
    Tunnel& t = *static_cast<Tunnel*>(self);
    Guard guard(t.lock_);
    if (!t.lost_) t.flight_.receive(m.op, m.src, t.target_, m.data, m.len, nowMs());
}

Reply Tunnel::ask(unsigned ecu) {
    most::Msg msg;
    {
        Guard guard(lock_);
        if (lost_ || !target_) return Reply(kLink);
        msg.dst = target_; msg.src = 0; msg.fblock = kBlock; msg.inst = kInstance; msg.fkt = kFunction;
        msg.opType = 0; msg.txType = 0; msg.varTag = 1; msg.varVal = 0; msg.hdrTag = 0xFFFFu;
        msg.data = request(ecu);
        flight_.begin(ecu, nowMs());
    }
    // the reply can arrive before send returns, so the flight begins first
    if (!most_.send(msg)) {
        Guard guard(lock_);
        flight_.cancel();
        return Reply(kLink);
    }
    for (;;) {
        usleep(20000);
        Guard guard(lock_);
        Reply reply;
        if (flight_.poll(nowMs(), reply)) return reply;
        if (lost_) {
            flight_.cancel();
            return Reply(kLink);
        }
    }
}

}
