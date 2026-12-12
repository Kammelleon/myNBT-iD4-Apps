// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// keep blocking DSI work off the thread that owns the deadlines
#include "platform/most-dsi/tunnel/transport/transport.h"

namespace nbt {
namespace tunnel {

Transport::Transport(Permit permit, void* context)
    : permit_(permit), context_(context), target_(0), read_(), queued_ms_(0), seen_up_(false), lost_(false),
      halted_(false), outstanding_(false), queued_(false), began_(false), sending_(false), send_failed_(false) {
    pthread_mutex_init(&mutex_, NULL);
    pthread_cond_init(&wake_, NULL);
}

bool Transport::start() {
    pthread_t thread;
    return most_.setInfoTap(&registry, this) && most_.addDevCtrl(kKey) && most_.addLinkListener(&link, this) &&
           most_.addRoute(kBlock, kInstance, kFunction, kReplyOp, &receive, this) &&
           pthread_create(&thread, NULL, &worker, this) == 0;
}

Connection Transport::connection() {
    Guard guard(mutex_);
    if (lost_) return Disconnected;
    return target_ && most_.state() == most::kUp ? Ready : Connecting;
}

bool Transport::submit(Read read, long long now_ms) {
    Guard guard(mutex_);
    if (halted_ || lost_ || outstanding_ || !target_ || most_.state() != most::kUp) return false;
    read_ = read;
    queued_ms_ = now_ms;
    outstanding_ = queued_ = true;
    began_ = send_failed_ = false;
    pthread_cond_signal(&wake_);
    return true;
}

Reply Transport::poll(long long now_ms) {
    Guard guard(mutex_);
    if (!outstanding_) return Reply();
    Reply reply = began_ ? flight_.poll(now_ms) : Reply();
    const bool deadline = began_ ? flight_.expired(now_ms) : now_ms >= queued_ms_ + kAnswerMs;
    if (lost_ || send_failed_) reply.status = LinkFailure;
    else if (!began_ && deadline) reply.status = Timeout;
    else if (sending_) {
        if (!deadline) reply.status = Waiting;
        else {
            lost_ = true;
            if (reply.status != Timeout) reply.status = LinkFailure;
        }
    }
    if (reply.status != Waiting) {
        flight_.cancel();
        outstanding_ = queued_ = false;
    }
    return reply;
}

void Transport::halt() {
    Guard guard(mutex_);
    halted_ = true;
    pthread_cond_signal(&wake_);
}

void* Transport::worker(void* self) {
    Transport& t = *static_cast<Transport*>(self);
    {
        Guard guard(t.mutex_);
        if (t.halted_) return NULL;
    }
    if (!t.most_.start("NBTPROJ_DIAG")) {
        Guard guard(t.mutex_);
        t.lost_ = true;
        return NULL;
    }
    while (t.sendNext()) {}
    return NULL;
}

bool Transport::sendNext() {
    most::Msg msg;
    {
        Guard guard(mutex_);
        while (!queued_ && !halted_) pthread_cond_wait(&wake_, &mutex_);
        if (halted_) return false;
        queued_ = false;
        const long long now_ms = monotonicMs();
        if (now_ms >= queued_ms_ + kAnswerMs) return true;
        if (lost_ || most_.state() != most::kUp || (permit_ && !permit_(context_)) ||
            !flight_.begin(read_, target_, most_.deviceId(), now_ms)) {
            send_failed_ = true;
            return true;
        }
        msg = request(read_, target_);
        began_ = sending_ = true;
    }
    // DSI send has no vendor timeout
    const bool sent = most_.send(msg);
    const long long returned_ms = monotonicMs();
    Guard guard(mutex_);
    sending_ = false;
    if (!sent || returned_ms < 0) send_failed_ = true;
    if (returned_ms >= 0 && flight_.expired(returned_ms) && flight_.poll(returned_ms).status != Timeout)
        send_failed_ = true;
    return true;
}

}
}
