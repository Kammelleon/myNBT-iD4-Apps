// SPDX-License-Identifier: GPL-3.0-only
// registration, the sending thread and the matching of answers
#include "apps/xdrive/switch/tunnel.hpp"
#include "platform/idrive/page_runtime.hpp"
#include <algorithm>
#include <errno.h>

namespace xdrive {
namespace most = nbt::most;
using page_runtime::now_ms;

namespace {
struct Guard {
    pthread_mutex_t& lock;
    explicit Guard(pthread_mutex_t& m) : lock(m) { pthread_mutex_lock(&lock); }
    ~Guard() { pthread_mutex_unlock(&lock); }
};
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

bool Tunnel::open(uint64_t until_ms) {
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
        client_.setGate(permit_);
    }
    const bool ok = client_.send(message);
    Guard guard(lock_);
    if (!ok && client_.withheld()) settle(Answer(withheld));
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
