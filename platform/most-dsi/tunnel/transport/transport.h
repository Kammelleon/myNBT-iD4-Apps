// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// diagnostic exchange over the MOST DSI client
#ifndef NBT_TUNNEL_TRANSPORT_H
#define NBT_TUNNEL_TRANSPORT_H

#include "platform/most-dsi/most/client.hpp"
#include "platform/most-dsi/tunnel/tunnel.h"

namespace nbt {
namespace tunnel {

enum Connection { Connecting, Ready, Disconnected };

class Transport {
public:
    typedef bool (*Permit)(void*);
    Transport(Permit permit, void* context);
    bool start();
    Connection connection();
    bool submit(Read read, long long now_ms);
    Reply poll(long long now_ms);
    void halt();

private:
    struct Guard {
        pthread_mutex_t& mutex;
        explicit Guard(pthread_mutex_t& mutex) : mutex(mutex) { pthread_mutex_lock(&mutex); }
        ~Guard() { pthread_mutex_unlock(&mutex); }
    };

    static void* worker(void* self);
    static void registry(uint32_t id, const uint8_t* data, uint32_t len, void* self);
    static void link(most::LinkState state, void* self);
    static void receive(const most::View& frame, void* self);
    bool sendNext();

    most::Client most_;
    Flight flight_;
    pthread_mutex_t mutex_;
    pthread_cond_t wake_;
    Permit permit_;
    void* context_;
    uint16_t target_;
    Read read_;
    long long queued_ms_;
    bool seen_up_, lost_, halted_, outstanding_, queued_, began_, sending_, send_failed_;
};

}
}
#endif
