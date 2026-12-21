// SPDX-License-Identifier: GPL-3.0-only
// one diagnostic question through the head unit's MOST tunnel and its answer
#ifndef APPS_XDRIVE_SWITCH_EXCHANGE_HPP
#define APPS_XDRIVE_SWITCH_EXCHANGE_HPP
#include "platform/most-dsi/most/msg.hpp"
#include <stddef.h>
#include <stdint.h>
#include <vector>

namespace xdrive {
enum Unit { engine = 0x12, gearbox = 0x18, transfer_case = 0x19, stability = 0x29, high_voltage = 0x3A };
enum { tunnel_block = 6, tunnel_instance = 0xF0, tunnel_function = 0x050, answer_operation = 0xC };

struct Question {
    uint8_t unit, size, echo;  // echo: how many bytes of the question a positive answer repeats
    uint8_t uds[4];

    static Question data(Unit unit, unsigned id);
    static Question set(Unit unit, unsigned id, uint8_t value);
    static Question live(uint8_t pid);
    static Question faults(Unit unit);
    bool writes() const { return uds[0] == 0x2E; }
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
