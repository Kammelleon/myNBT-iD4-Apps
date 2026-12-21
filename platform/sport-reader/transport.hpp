// SPDX-License-Identifier: GPL-3.0-only
// asynchronous MOST registration and read requests
#ifndef PLATFORM_SPORT_READER_TRANSPORT_HPP
#define PLATFORM_SPORT_READER_TRANSPORT_HPP

#include "platform/sport-reader/session.hpp"
#include "platform/most-dsi/most/client.hpp"
#include <signal.h>

namespace sport {

struct Guard {
    pthread_mutex_t& lock;
    explicit Guard(pthread_mutex_t& m) : lock(m) { pthread_mutex_lock(&lock); }
    ~Guard() { pthread_mutex_unlock(&lock); }
};

class Transport {
public:
    Transport();
    // a fixed mask replaces the page's want file, for one-shot reads
    bool start(const volatile sig_atomic_t* stop, unsigned fixed = 0);
    Status poll(unsigned mask, Samples& samples, bool& updated, Event& event);
    // the session state without asking for another read
    Status settled(Event& event);
    // the wait before the next read may go, or 0 while one is in flight
    long long idleMs();
    // waits for the answer to the last request; false when it did not come and can still turn up
    bool settle();
    bool unanswered();

private:
    static void link(nbt::most::LinkState state, void* self);
    static void registry(uint32_t id, const uint8_t* bytes, uint32_t size, void* self);
    static void receive(const nbt::most::View& frame, void* self);
    static void* worker(void* self);
    bool send();

    nbt::most::Client most_;
    pthread_mutex_t lock_;
    pthread_cond_t wake_;
    const volatile sig_atomic_t* stop_;
    Session session_;
    unsigned target_, device_, fixed_;
    bool up_;
    long long due_ms_;
};

}

#endif
