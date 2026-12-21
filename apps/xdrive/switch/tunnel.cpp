// SPDX-License-Identifier: GPL-3.0-only
// registration, the questions and the thread that sends them
#include "apps/xdrive/switch/tunnel.hpp"
#include "platform/idrive/page_runtime.hpp"
#include <algorithm>
#include <errno.h>

namespace xdrive {
namespace most = nbt::most;
using page_runtime::now_ms;

namespace {
// the client's gate has no argument; the program has one tunnel
Tunnel* only;
}

Tunnel::Tunnel() : target_(0), device_(0), up_(false), broken_(false), phase_(idle), question_(), permit_(NULL),
                   due_ms_(0), started_ms_(0), until_ms_(0), quiet_ms_(0) {
    pthread_condattr_t clock;
    pthread_condattr_init(&clock);
    pthread_condattr_setclock(&clock, CLOCK_MONOTONIC);
    pthread_mutex_init(&lock_, NULL);
    pthread_cond_init(&changed_, &clock);
}

// under the lock; false when the moment has come
bool Tunnel::wait(uint64_t until_ms) {
    const timespec end = {time_t(until_ms / 1000), long(until_ms % 1000) * 1000000};
    return pthread_cond_timedwait(&changed_, &lock_, &end) != ETIMEDOUT && now_ms() < until_ms;
}

// the last look: the question is still wanted, the way to the tunnel still holds and the permission stands
bool Tunnel::mayLeave() {
    Guard guard(only->lock_);
    return only->phase_ == sending && !only->broken_ && (!only->permit_ || only->permit_());
}

bool Tunnel::open(uint64_t until_ms) {
    only = this;
    pthread_t thread;
    if (!client_.setInfoTap(&registry, this) || !client_.addLinkListener(&link, this) ||
        !client_.addDevCtrl((tunnel_block << 8) | tunnel_instance) ||
        !client_.addRoute(tunnel_block, tunnel_instance, tunnel_function, most::kAny, &receive, this) ||
        pthread_create(&thread, NULL, &sender, this)) return false;
    Guard guard(lock_);
    while (!broken_ && !(up_ && target_))
        if (!wait(until_ms)) broken_ = true;
    return !broken_;
}

Answer Tunnel::ask(const Question& question, uint64_t until_ms, Permit permit) {
    Guard guard(lock_);
    started_ms_ = now_ms();
    if (broken_ || started_ms_ >= until_ms) return Answer(broken_ ? broken : withheld);
    question_ = question;
    permit_ = permit;
    answer_ = Answer();
    until_ms_ = until_ms;
    due_ms_ = std::min(until_ms, started_ms_ + (question.writes() ? write_answer_ms : answer_ms));
    phase_ = queued;
    pthread_cond_broadcast(&changed_);
    while (phase_ != settled && !broken_)
        if (!wait(due_ms_) && now_ms() >= due_ms_) break;
    const bool left = phase_ != queued;
    // a send that still blocks would mix the next question with this one
    if (phase_ == sending) broken_ = true;
    if (phase_ != settled) answer_ = Answer(!left ? withheld : broken_ ? broken : silent);
    if (answer_.state == silent || answer_.state == broken) quiet_ms_ = now_ms() + pending_ms;
    phase_ = idle;
    return answer_;
}

void* Tunnel::sender(void* self) {
    Tunnel& t = *static_cast<Tunnel*>(self);
    const bool started = t.client_.start("NBTPROJ_XSWITCH");
    if (!started) {
        Guard guard(t.lock_);
        t.broken_ = true;
        pthread_cond_broadcast(&t.changed_);
    }
    while (started && t.send()) {}
    return NULL;
}

bool Tunnel::send() {
    most::Msg message;
    {
        Guard guard(lock_);
        while (phase_ != queued && !broken_) pthread_cond_wait(&changed_, &lock_);
        if (broken_) return false;
        message = frame(question_, target_);
        const bool linked = client_.state() == most::kUp && client_.deviceId() == device_;
        if (!linked) broken_ = true;
        if (!linked || now_ms() >= due_ms_ || (permit_ && !permit_())) {
            settle(Answer(withheld));
            return !broken_;
        }
        phase_ = sending;
    }
    // only for this message: the client's own registration goes through the same way
    client_.setGate(&mayLeave);
    const bool ok = client_.send(message);
    client_.setGate(NULL);
    Guard guard(lock_);
    if (!ok && client_.withheld() && phase_ == sending) settle(Answer(withheld));
    else if (!ok) broken_ = true;
    // the answer can come before the send returns
    if (phase_ == sending) phase_ = answer_.state == silent ? sent : settled;
    pthread_cond_broadcast(&changed_);
    return !broken_;
}

// under the lock
void Tunnel::settle(const Answer& answer) {
    answer_ = answer;
    answer_.at_ms = now_ms();
    if (phase_ != sending) phase_ = settled;
    pthread_cond_broadcast(&changed_);
}
}
