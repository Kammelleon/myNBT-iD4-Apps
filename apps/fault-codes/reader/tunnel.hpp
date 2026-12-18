// SPDX-License-Identifier: GPL-3.0-only
// the diagnostic tunnel: one fault memory read at a time through the MOST client
#ifndef APPS_FAULT_CODES_READER_TUNNEL_HPP
#define APPS_FAULT_CODES_READER_TUNNEL_HPP

#include "apps/fault-codes/reader/flight.hpp"
#include "platform/most-dsi/most/client.hpp"

namespace faults {

// the tunnel's FBlock, instance and function
enum { kBlock = 0x06, kInstance = 0xF0, kFunction = 0x050, kKey = (kBlock << 8) | kInstance };

class Tunnel {
public:
    Tunnel();
    bool start();
    bool up() const { return most_.state() == nbt::most::kUp; }
    bool lost();
    unsigned target();
    // blocks until the reply or its deadline; called from one thread
    Reply ask(unsigned ecu);

private:
    static void registry(uint32_t id, const uint8_t* p, uint32_t len, void* self);
    static void link(nbt::most::LinkState state, void* self);
    static void receive(const nbt::most::View& m, void* self);

    nbt::most::Client most_;
    pthread_mutex_t lock_;
    unsigned target_;
    bool seen_up_, lost_;
    Flight flight_;
};

}

#endif
