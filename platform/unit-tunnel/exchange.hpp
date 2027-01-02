// SPDX-License-Identifier: GPL-3.0-only
// one diagnostic question through the head unit's MOST tunnel and its answer
#ifndef PLATFORM_UNIT_TUNNEL_EXCHANGE_HPP
#define PLATFORM_UNIT_TUNNEL_EXCHANGE_HPP
#include "platform/most-dsi/most/msg.hpp"
#include <stddef.h>
#include <stdint.h>
#include <vector>

namespace unit_tunnel {
enum { tunnel_block = 6, tunnel_instance = 0xF0, tunnel_function = 0x050, answer_operation = 0xC };

struct Question {
    uint8_t unit, size, echo;  // echo: how many bytes of the question a positive answer repeats
    uint8_t uds[104];  // room for the filter's service record

    static Question data(uint8_t unit, unsigned id);
    static Question set(uint8_t unit, unsigned id, uint8_t value);
    // OBD mode 01 of the engine
    static Question live(uint8_t pid);
    // input output control, whose answer has to repeat all of the first echo bytes
    static Question control(uint8_t unit, const uint8_t* bytes, uint8_t size, uint8_t echo);
    // bytes of the engine unit's memory; the answer does not repeat the address
    static Question memory(uint32_t address, uint8_t count);
    bool writes() const { return uds[0] == 0x2E || uds[0] == 0x2F; }
};

enum State { silent, answered, refused, tunnel_refused, pending, stray, withheld, broken };

struct Answer {
    State state;
    unsigned code;            // the refusal
    uint64_t at_ms;           // when it came
    std::vector<uint8_t> uds;  // a positive answer with its echo

    explicit Answer(State s = silent) : state(s), code(0), at_ms(0) {}
    bool ok(size_t size) const { return state == answered && uds.size() == size; }
    unsigned byte(size_t i) const { return i < uds.size() ? uds[i] : 0; }
};

nbt::most::Msg frame(const Question& question, unsigned target);
bool fromTunnel(const nbt::most::View& message, unsigned target, unsigned device);
Answer decode(const Question& question, const uint8_t* bytes, size_t size);
// the tunnel's address from the MOST registry; false when it is ambiguous or changed
bool findTunnel(const uint8_t* bytes, size_t size, unsigned& target);
// the index in an F150 answer, zero when it is none
unsigned softwareIndex(const Answer& answer);
}
#endif
