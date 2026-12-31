// SPDX-License-Identifier: GPL-3.0-only
// a pretend engine with one or two units that writes down every control request it gets
#ifndef PLATFORM_ENGINE_CONTROL_TEST_ENGINE_HOST_HPP
#define PLATFORM_ENGINE_CONTROL_TEST_ENGINE_HOST_HPP
#include "platform/engine-control/operation.hpp"
#include "platform/engine-control/test_server_host.hpp"
#include <assert.h>
#include <stdio.h>
#include <unistd.h>

using namespace engine_control;

static struct Engine {
    unsigned index;
    uint8_t speed, refusal, echo_flip;
    unsigned rpm;
    bool outer, second, stubborn, keeps;  // the second unit refuses to open, both refuse to give the flap back
    unsigned slow_ms;
    uint8_t maps, map;  // the highest map and the active one, both from zero
    bool other_tune, keeps_map;
} engine;
static std::string sent;  // every control request with its unit
static unsigned writes, stop_after;

static std::vector<uint8_t> answerOf(uint8_t unit, const std::vector<uint8_t>& q) {
    std::vector<uint8_t> r;
    if (unit == 0x13 && !engine.second) return r;
    if (q[0] == 0x22) {
        const uint8_t index[] = {0x62, 0xF1, 0x50, uint8_t(engine.index >> 16), uint8_t(engine.index >> 8),
                                 uint8_t(engine.index)};
        return std::vector<uint8_t>(index, index + sizeof index);
    }
    if (q[0] == 0x23) {
        assert(q.size() == 8 && q[1] == 0x24);
        const uint8_t name[] = {0x63, 'M', 'H', 'D', uint8_t(engine.other_tune ? '1' : '2')};
        if (q[2] == 0x80 && q[4] == 0xFA && q[7] == 4) return std::vector<uint8_t>(name, name + sizeof name);
        assert(q[2] == 0x8F && q[3] == 0xE8 && !q[4] && (q[5] == 0x4B || q[5] == 0x45) && q[7] == 1);
        r.push_back(0x63);
        r.push_back(q[5] == 0x4B ? engine.maps : engine.map);
        return r;
    }
    if (q[0] == 0x01) {
        r.assign(q.begin(), q.end());
        r[0] = 0x41;
        if (q[1] == 0x0C) r.push_back(uint8_t(engine.rpm * 4 >> 8));
        r.push_back(q[1] == 0x0C ? uint8_t(engine.rpm * 4) : engine.speed);
        return r;
    }
    char text[4];
    snprintf(text, sizeof text, "%02X:", unit);
    sent += text;
    for (size_t i = 0; i < q.size(); ++i) snprintf(text, sizeof text, "%02X", q[i]), sent += text;
    sent += " ";
    if (++writes == stop_after) cancelled = 1;
    if (unit == 0x12 && q.size() > 3 && q[3] == 0) usleep(engine.slow_ms * 1000);
    if (engine.outer) return std::vector<uint8_t>(1, 0x25);
    const bool no = q.size() > 4 ? engine.stubborn && unit == 0x13 : engine.keeps;
    if (engine.refusal || no) {
        const uint8_t no[] = {0x7F, 0x2F, uint8_t(engine.refusal ? engine.refusal : 0x22)};
        return std::vector<uint8_t>(no, no + sizeof no);
    }
    if (q[1] == 1 && !engine.keeps_map) engine.map = q[2];
    r.assign(q.begin(), q.begin() + (q.size() > 4 ? 4 : q.size()));
    r[0] = 0x6F;
    r.back() ^= engine.echo_flip;
    return r;
}

static void car(unsigned index) {
    engine = Engine();
    engine.index = index;
    engine.rpm = 700;
    sent.clear();
    writes = stop_after = 0;
    cancelled = 0;
}
#endif
