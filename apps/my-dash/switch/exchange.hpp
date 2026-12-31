// SPDX-License-Identifier: GPL-3.0-only
// one diagnostic question through the head unit's MOST tunnel and its answer
#ifndef APPS_MY_DASH_SWITCH_EXCHANGE_HPP
#define APPS_MY_DASH_SWITCH_EXCHANGE_HPP
#include "platform/most-dsi/most/msg.hpp"
#include <stddef.h>
#include <stdint.h>
#include <vector>

namespace dash {
enum Unit { engine = 0x12, transfer_case = 0x19 };
enum Flap { flap_automatic, flap_open, flap_closed };
enum Cooling { cooling_normal, cooling_most };
enum Drive { four_wheels, two_wheels, sport_mode, unknown_drive };
enum { tunnel_block = 6, tunnel_instance = 0xF0, tunnel_function = 0x050, answer_operation = 0xC };

struct Question {
    uint8_t unit, size, echo;  // echo: how many bytes of the question a positive answer repeats
    uint8_t uds[8];

    static Question data(Unit unit, unsigned id);
    // MHD+ and xDelete Live put these functions into the control units
    static Question setMap(unsigned map);
    static Question setFlap(Flap flap);
    static Question setCooling(Cooling cooling);
    static Question setDrive(Drive drive);
    static Question live(uint8_t pid);
    // bytes of the engine unit's memory, as MHD itself reads them
    static Question memory(uint32_t address, uint8_t count);
    bool writes() const { return uds[0] == 0x2F || uds[0] == 0x31; }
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
// the drive that xDelete Live reports in the answer to 400B
Drive driveOf(const Answer& answer);
}
#endif
