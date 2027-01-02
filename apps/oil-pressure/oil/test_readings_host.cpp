// SPDX-License-Identifier: GPL-3.0-only
// the pressure above the air around, its extremes, the oil sensor and what is asked when
#include "apps/oil-pressure/oil/oil.hpp"
#include <assert.h>
#include <stdio.h>

using namespace oil;

static const char* const n55 = "12 586F 2 1 1 0 1\n12 4201 2 0.0390625 1 0 0\n12 4425 2 0.1 1 0 1\n12 5862 2 1 1 0 0\n";
enum { air = 25574 };  // 999 hPa

static Value known(int number) {
    const Value v = {number, true};
    return v;
}

static void install(Readings& r) {
    sport::ChannelScale scales[channels];
    assert(sport::parseChannels(n55, scales, channels));
    r.useChannels(scales);
}

// one look of the page: replies first, then the time, then what iDrive reports
static void look(Readings& r, uint64_t ms, int rpm, unsigned hpa) {
    if (hpa) r.reply(pressure, hpa, ms - 10);
    r.tick(ms);
    r.car(known(rpm), known(80));
}

static void standing() {
    Readings r;
    assert(!r.wanted(1000) && r.view().state == View::unset);
    install(r);
    // the oil sensor is asked once the pressure answers
    assert(r.wanted(1000) == 3 && r.view().state == View::waiting);
    // an M2 with its engine off: 999 hPa of oil in 999 hPa of air
    assert(r.reply(pressure, 0x03E7, 1000) && !r.view().now.valid && r.reply(ambient, air, 1100));
    look(r, 1200, 0, 0);
    assert(r.view().state == View::off && r.view().now.number == 0 && !r.view().lowest.valid);
    assert(r.wanted(1200) == 13 && r.wanted(31100) == 15 && !r.view().highest.valid);
}

static void running() {
    Readings r;
    install(r);
    r.reply(ambient, air, 900);
    look(r, 1000, 700, 0);
    // the peak of a start counts, the low pressure before it does not
    look(r, 1300, 700, 1200);
    look(r, 1600, 900, 0x153C);
    assert(r.view().state == View::running && r.view().highest.number == 444 && !r.view().lowest.valid);
    for (uint64_t ms = 1900; ms <= 12000; ms += 300) look(r, ms, 700, ms < 9000 ? 2816 : 3400);
    assert(r.view().now.number == 240 && r.view().lowest.number == 182 && r.view().highest.number == 444);
    // the pressure falls before the engine speed does, and that is no lowest value
    look(r, 12300, 700, 1800);
    look(r, 12600, 600, 1010);
    for (uint64_t ms = 12900; ms <= 14700; ms += 300) look(r, ms, 600, 1000);
    look(r, 15000, 0, 1000);
    assert(r.view().state == View::off && r.view().lowest.number == 182);
    for (uint64_t ms = 15300; ms <= 24000; ms += 300) look(r, ms, 700, 3400);
    assert(r.view().lowest.number == 182);
    r.tick(26600);
    assert(r.view().state == View::waiting && r.view().lowest.number == 182);
    assert(!r.reply(pressure, 0x8000, 26700) && !r.reply(pressure, 0x7FFF, 26700) && !r.view().now.valid);
    r.refuse(pressure);
    assert(!(r.wanted(26800) & 1));
    r.reset();
    assert(!r.view().lowest.valid && (r.wanted(26900) & 1));
}

// the engine's own sensor comes before what iDrive says; it must not cost the pressure its turns
// the target counts from zero like the pressure, and an engine without an answer is not asked for ever
static void target() {
    Readings r;
    install(r);
    r.reply(ambient, air, 900);
    look(r, 1000, 700, 2816);
    assert(!r.view().aim.valid && r.reply(aim, 3557, 1100) && r.view().aim.number == 256);
    assert(!(r.wanted(1200) & 8) && (r.wanted(2100) & 8));
    for (uint64_t ms = 2100; ms <= 9000; ms += 300) look(r, ms, 700, 2816);
    assert(!(r.wanted(9000) & 8) && !r.view().aim.valid && r.view().now.valid);
}

static void oilSensor() {
    Readings r;
    install(r);
    r.reply(ambient, air, 900);
    look(r, 1000, 700, 2816);
    assert(r.view().celsius.number == 80 && r.reply(sensor, 931, 1100) && r.view().celsius.number == 93);
    assert(!(r.wanted(1200) & 4) && (r.wanted(6200) & 4));
    // zero degrees: nothing there, and not asked again at once
    assert(!r.reply(sensor, 0, 6300) && r.view().celsius.number == 80 && !(r.wanted(6400) & 4));
    for (uint64_t ms = 6600; ms <= 18000; ms += 300) look(r, ms, 700, 2816);
    assert(r.wanted(18000) == 1);
    Readings quiet;
    install(quiet);
    // before the pressure answers nothing is given up, because the whole car may be asleep
    for (uint64_t ms = 1000; ms <= 20000; ms += 500) look(quiet, ms, 0, 0);
    assert(quiet.wanted(20000) == 3);
}

// with the ignition off nothing answers, and that gives up neither the oil sensor nor the target
static void ignitionOff() {
    Readings r;
    install(r);
    r.reply(ambient, air, 900);
    look(r, 1000, 700, 2816);
    for (uint64_t ms = 1300; ms <= 40000; ms += 300) look(r, ms, 0, 0);
    assert((r.wanted(40000) & 12) == 12);
}

// what the driver saw first counts, and one bad air pressure does not blank the gauge
static void airPressure() {
    Readings r;
    install(r);
    look(r, 1300, 800, 5500);
    assert(!r.view().now.valid && r.reply(ambient, 25600, 1500));
    look(r, 1600, 800, 0);
    assert(r.view().now.number == 450 && r.view().highest.number == 450);
    look(r, 1900, 800, 3000);
    assert(r.view().highest.number == 450 && r.view().now.number == 200);
    assert((r.wanted(31600) & 2) && !r.reply(ambient, 0xFFFF, 31700) && (r.wanted(31900) & 2));
    look(r, 32000, 800, 3000);
    assert(r.view().now.number == 200);
}

int main() {
    standing();
    running();
    target();
    oilSensor();
    ignitionOff();
    airPressure();
    puts("oil pressure readings verified");
}
