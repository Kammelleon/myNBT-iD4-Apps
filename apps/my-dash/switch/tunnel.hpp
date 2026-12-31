// SPDX-License-Identifier: GPL-3.0-only
// one question at a time through the MOST tunnel; a thread of its own sends, because a DSI send can block
#ifndef APPS_MY_DASH_SWITCH_TUNNEL_HPP
#define APPS_MY_DASH_SWITCH_TUNNEL_HPP
#include "apps/my-dash/switch/exchange.hpp"
#include "platform/most-dsi/most/client.hpp"
#include <pthread.h>

namespace dash {
// asked in the sending thread under the tunnel's lock, the last time right before the message leaves
typedef bool (*Permit)();

struct Guard {
    pthread_mutex_t& lock;
    explicit Guard(pthread_mutex_t& m) : lock(m) { pthread_mutex_lock(&lock); }
    ~Guard() { pthread_mutex_unlock(&lock); }
};

class Tunnel {
public:
    enum { answer_ms = 1000, write_answer_ms = 2000, pending_ms = 5000 };

    Tunnel();
    bool open(uint64_t until_ms);
    // withheld: it was not sent; silent and broken: it may have been
    Answer ask(const Question& question, uint64_t until_ms, Permit permit = NULL);

    // when a late answer to any question can no longer come; zero when all were answered
    uint64_t quietFrom() const { return quiet_ms_; }

private:
    static void* sender(void* self);
    static bool mayLeave();
    static void registry(uint32_t id, const uint8_t* bytes, uint32_t size, void* self);
    static void link(nbt::most::LinkState state, void* self);
    static void receive(const nbt::most::View& message, void* self);
    bool send();
    void settle(const Answer& answer);
    bool wait(uint64_t until_ms);

    nbt::most::Client client_;
    pthread_mutex_t lock_;
    pthread_cond_t changed_;
    unsigned target_, device_;
    bool up_, broken_;
    enum { idle, queued, sending, sent, settled } phase_;
    Question question_;
    Permit permit_;
    Answer answer_;
    uint64_t due_ms_, started_ms_, until_ms_, quiet_ms_;
};
}
#endif
