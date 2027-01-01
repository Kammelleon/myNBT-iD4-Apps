// SPDX-License-Identifier: GPL-3.0-only
// replies as cars gave them, the direction of the current, missing values and their ages
#include "apps/battery/battery/readings.hpp"
#include <assert.h>
#include <stdio.h>

using namespace battery;

static const char* const petrol = "12 402B 2 0.00025 1 6 0 @2\n12 402B 2 0.08 1 -200 0 @4\n12 402B 2 0.1 1 0 1 @0\n"
    "12 4604 2 0.125 1 0 1\n12 5898 2 0.001 1 0 0\n12 586B 1 14.9333334 1 0 0\n12 586C 1 14.9333334 1 0 0\n"
    "12 586E 1 14.9333334 1 0 0\n";
static sport::ChannelScale scales[channels];

static View after(const unsigned (&raw)[channels], uint64_t age = 0) {
    Readings r;
    assert(r.asks(1000) == 0xFF);
    for (unsigned i = 0; i < channels; ++i) r.reply(i, scales[i], raw[i], 1000);
    r.charge(82, true, 1000);
    r.expire(1000 + age);
    return r.view();
}

static void directions() {
    // 14.89 V with 9.3 A into the battery, 62 A from the alternator, 15.0 V wanted
    const unsigned charging[channels] = {0x8AF8, 0x0950, 20, 0x01F3, 0x3A98, 0, 0, 0};
    View v = after(charging);
    assert(v.state == View::charging && v.volts.number == 149 && v.amps.number == 93 && v.celsius.number == 20);
    assert(v.alternator.number == 62 && v.wanted.number == 150 && v.percent.number == 82 && !v.low());
    assert(v.drain.valid && !v.drain.number && !v.hours());
    // 11.57 V with 191 A out of it, and an alternator that is not wanted
    const unsigned starting[channels] = {0x5700, 0x131D, 60, 0, 0x2968, 1, 0, 0};
    v = after(starting);
    assert(v.state == View::supplying && v.volts.number == 116 && v.amps.number == 1914 && v.celsius.number == 60);
    assert(v.alternator.valid && !v.alternator.number && !v.wanted.valid && v.drained().number == 15);
    const unsigned steady[channels] = {0x80C0, 0x09BE, 0xFFEC, 0xFFFC, 0x3840, 5, 2, 1};
    v = after(steady);
    assert(v.state == View::steady && v.amps.number == 5 && v.heat(false).number == -2 && !v.alternator.number);
    assert(v.hours() && v.drain.number == 119 && v.drained().number == 2 && v.heat(true).number == 28);
}

static void thresholds() {
    // 0.96 A either way is shown as 1.0 and is still steady, 1.04 A is not
    const unsigned raw[][2] = {{0x09B8, View::steady}, {0x09D0, View::steady}, {0x09B7, View::charging},
                               {0x09D1, View::supplying}};
    for (unsigned i = 0; i < 4; ++i) {
        const unsigned reply[channels] = {0x80C0, raw[i][0], 183, 0, 0, 0, 0, 0};
        const View v = after(reply);
        assert(v.amps.number == 10 && unsigned(v.state) == raw[i][1]);
        // 18.3 C is nearer to 65 F than what 18 C would give
        assert(v.heat(false).number == 18 && v.heat(true).number == 65);
    }
}

static void missing() {
    // a sensor without values, and limits that no battery reaches
    const unsigned none[channels] = {0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF, 0, 0, 0};
    View v = after(none);
    assert(v.state == View::waiting && !v.volts.valid && !v.amps.valid && !v.celsius.valid && !v.alternator.valid);
    assert(!v.wanted.valid && v.drain.valid && v.percent.valid);
    const unsigned charging[channels] = {0x8AF8, 0x0950, 20, 0x01F3, 0x3A98, 0, 0, 0};
    assert(after(charging, Readings::fresh_ms).volts.valid);
    v = after(charging, Readings::fresh_ms + 1);
    assert(v.state == View::waiting && !v.volts.valid && v.percent.valid && v.old && v.drain.valid);
    assert(!after(charging, Readings::slow_ms + 1).drain.valid);
}

static void asking() {
    Readings r;
    r.refuse(wanted);
    for (unsigned i = rest_80ma; i < channels; ++i) r.reply(i, scales[i], 0, 1000);
    assert(r.asks(2000) == 0xF && r.asks(1000 + Readings::rest_ms) == 0xEF);
    r.reply(rest_200ma, scales[rest_200ma], 0, 0);
    r.expire(2000);
    assert(!r.view().drain.valid);
    // a refusal takes the last value and its word away at once
    r.reply(current, scales[current], 0x0950, 2000);
    assert(r.view().state == View::charging);
    r.refuse(current);
    assert(r.view().state == View::waiting && !r.view().amps.valid && !(r.asks(3000) & 2u));
}

int main() {
    assert(sport::parseChannels(petrol, scales, channels));
    directions();
    thresholds();
    missing();
    asking();
    puts("Battery readings verified");
}
