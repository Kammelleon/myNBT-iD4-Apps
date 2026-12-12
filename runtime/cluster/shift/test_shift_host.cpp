// SPDX-License-Identifier: GPL-3.0-only
// replay configuration, engine speed and clock-driven stage transitions
#include "runtime/cluster/shift/shift.h"
#include <assert.h>
#include <stdio.h>

namespace {

unsigned errors;
void bad(const char*) { ++errors; }

void config()
{
    const shift::Config absent = shift::readConfig("missing-shift-light", bad);
    assert(absent.mode == shift::Off && errors == 0);
    FILE* file = fopen("shift-light", "w");
    assert(file);
    fputs("# parked\r\nmode=listen\r\nstart=4500\nstep=350\ncue=6400\n", file);
    fputs("mode=other\nstep=99\ncue=99999999999999999999999\nhysteresis=-1\nstale_ms=bad\n", file);
    fputs("unknown=1\nmissing_equals\n", file);
    for (unsigned i = 0; i < 120; ++i) fputc('x', file);
    fputs("\nstale_ms=500", file);
    fclose(file);
    const shift::Config read = shift::readConfig("shift-light", bad);
    assert(read.mode == shift::Listen && errors == 8);
    assert(read.start_rpm == 4500 && read.step_rpm == 350 && read.cue_rpm == 6400);
    assert(read.hysteresis_rpm == 150 && read.stale_ms == 500);

    file = fopen("shift-light", "w");
    assert(file);
    fputs("cue=5500\n", file);
    fclose(file);
    const shift::Config defaults = shift::readConfig("shift-light", bad);
    assert(defaults.mode == shift::Light && defaults.cue_rpm == 6000 && errors == 9);
}

void decoding()
{
    uint8_t bytes[] = {0, 0, 0};
    for (unsigned word = 0; word <= 0xffff; ++word) {
        bytes[0] = word >> 8;
        bytes[1] = word & 0xff;
        assert(shift::decodeRpm(bytes, 2) == (word == 0xffff ? -1 : static_cast<int>(word / 4)));
    }
    assert(shift::decodeRpm(bytes, 0) == -1 && shift::decodeRpm(bytes, 1) == -1);
    assert(shift::decodeRpm(bytes, 3) == -1 && shift::decodeRpm(NULL, 2) == -1);
    assert(!shift::plausibleRpm(-1, 2000, 100) && !shift::plausibleRpm(8001, -1, 100));
    assert(!shift::plausibleRpm(6200, 2000, 100) && shift::plausibleRpm(6200, 5300, 100));
}

struct Replay {
    shift::Config config;
    shift::Stages state;
    shift::Sample sample;
    Replay() : sample() { sample.gear = 5; }
    shift::Picture at(uint32_t now_ms, int rpm)
    {
        sample.at_ms = now_ms;
        sample.rpm = rpm;
        return shift::update(state, config, sample, now_ms);
    }
};

void climb()
{
    Replay r;
    assert(r.at(0, 4799) == shift::Blank);
    assert(r.at(100, 4800) == shift::One);
    assert(r.at(200, 5200) == shift::Two);
    assert(r.at(300, 5600) == shift::Three);
    assert(r.at(400, 6000) == shift::Cue);
    assert(r.at(649, 6100) == shift::Cue);
    assert(r.at(650, 6100) == shift::Three);
    assert(r.at(700, 5900) == shift::Three && r.at(800, 6100) == shift::Three);
    assert(r.at(850, 5499) == shift::Three && r.at(900, 5449) == shift::Two);
    assert(r.at(1000, 6200) == shift::Cue);
    assert(r.at(1050, 4600) == shift::Blank);
    assert(r.at(1100, 5600) == shift::Three);
}

void selectorAndFreshness()
{
    Replay r;
    assert(r.at(100, 6100) == shift::Cue);
    r.sample.gear = 6;
    ++r.sample.gear_epoch;
    assert(r.at(150, 4900) == shift::Blank);
    assert(r.at(500, 6100) == shift::Cue);
    r.sample.gear = 5;
    ++r.sample.gear_epoch;
    assert(r.at(550, 6300) == shift::Blank);
    assert(r.at(700, 6300) == shift::Blank);
    assert(r.at(900, 4500) == shift::Blank);
    for (int code = 0; code <= 15; ++code) {
        if (code != 0 && code != 2 && code != 15) continue;
        r.sample.gear = code;
        ++r.sample.gear_epoch;
        assert(r.at(1000, 6500) == shift::Blank && r.at(1350, 6500) == shift::Blank);
    }
    Replay stale;
    assert(stale.at(0xfffffff0, 6100) == shift::Cue);
    assert(shift::update(stale.state, stale.config, stale.sample, 0x20) == shift::Cue);
    assert(shift::update(stale.state, stale.config, stale.sample, 0x100) == shift::Three);
    assert(shift::update(stale.state, stale.config, stale.sample, 0x181) == shift::Blank);
    assert(stale.at(0x190, -1) == shift::Blank);
}

} // namespace

int main()
{
    config();
    decoding();
    climb();
    selectorAndFreshness();
}
