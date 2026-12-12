// SPDX-License-Identifier: GPL-3.0-only
// keep blocking DSI registration and sends off the operation thread
#include "apps/fault-codes/reader/most_transport.hpp"

namespace faults {

Tunnel::Tunnel() : target_(0), device_(0), broken_(false), ready_(false), dispatch_(false),
                   sent_(false), finished_(false), active_(false), request_(kIdentify), window_(0, 0) {}

bool Tunnel::open(Millis deadline_ms) {
    const Millis due_ms = std::min(deadline_ms, nowMs() + 5000);
    pthread_t thread;
    if (nowMs() >= due_ms || pthread_mutex_init(&lock_, NULL) || pthread_cond_init(&wake_, NULL) ||
        !client_.setTap(&receive, this) || !client_.setInfoTap(&registry, this) ||
        !client_.addDevCtrl(kKey) || !client_.addLinkListener(&link, this) ||
        pthread_create(&thread, NULL, &worker, this)) return false;
    while (nowMs() < due_ms) {
        {
            Guard guard(lock_);
            if (broken_) return false;
            if (ready_ && device_ && target_) return true;
        }
        sleepUntil(std::min(due_ms, nowMs() + 10));
    }
    Guard guard(lock_);
    broken_ = true;
    pthread_cond_signal(&wake_);
    return false;
}

Reply Tunnel::ask(const Request& req, Millis deadline_ms) {
    {
        Guard guard(lock_);
        if (broken_ || nowMs() >= deadline_ms) return Reply(kLink);
        request_ = req;
        window_ = ReplyWindow(nowMs(), deadline_ms);
        reply_ = Reply();
        fragments_.reset();
        sent_ = finished_ = false;
        active_ = dispatch_ = true;
        pthread_cond_signal(&wake_);
    }

    for (;;) {
        Millis due_ms;
        {
            Guard guard(lock_);
            due_ms = window_.due();
            if (sent_ && finished_) { active_ = false; return reply_; }
            if (broken_ || nowMs() >= due_ms) {
                active_ = dispatch_ = false;
                if (!sent_) broken_ = true;
                if (fragments_.active()) return fragments_.decode(req, false);
                if (broken_ && reply_.state != kIncomplete) reply_.state = kLink;
                if (reply_.state == kPending) reply_.state = kNoReply;
                return reply_;
            }
        }
        sleepUntil(std::min(due_ms, nowMs() + 10));
    }
}

void* Tunnel::worker(void* self) {
    Tunnel& t = *static_cast<Tunnel*>(self);
    if (!t.client_.start("NBTPROJ_DIAG")) {
        Guard guard(t.lock_);
        t.broken_ = true;
        return NULL;
    }
    while (t.send()) {}
    return NULL;
}

bool Tunnel::send() {
    most::Msg message;
    {
        Guard guard(lock_);
        while (!dispatch_ && !broken_) pthread_cond_wait(&wake_, &lock_);
        if (broken_) return false;
        dispatch_ = false;
        if (!active_ || nowMs() >= window_.due()) return true;
        if (client_.state() != most::kUp || client_.deviceId() != device_) {
            broken_ = true;
            return false;
        }
        message = tunnelRequest(request_, target_);
    }
    const bool success = client_.send(message);
    Guard guard(lock_);
    sent_ = success && nowMs() < window_.due();
    if (!sent_) broken_ = true;
    return !broken_;
}

}
