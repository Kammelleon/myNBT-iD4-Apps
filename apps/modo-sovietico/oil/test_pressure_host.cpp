// SPDX-License-Identifier: GPL-3.0-only
// the pressure above the air around, its extremes and its scale
#include "apps/modo-sovietico/oil/oil.hpp"
#include <assert.h>
#include <stdio.h>

using namespace oil;
enum { air = 25574 };  // 999 hPa

static void install(Pressure& p) {
    sport::ChannelScale scales[2];
    assert(sport::parseChannels("12 586F 2 1 1 0 1\n12 4201 2 0.0390625 1 0 0\n", scales, 2));
    p.enter(scales[0], scales[1]);
}

// one look of the page: a reply first, then the time, then what iDrive reports
static void look(Pressure& p, uint64_t ms, int rpm, unsigned hpa) {
    if (hpa) p.reply(hpa, ms - 10);
    p.tick(ms);
    const Value turning = {rpm, true};
    p.engine(turning);
}

static void standing() {
    Pressure p;
    assert(!p.wanted());
    install(p);
    assert(p.wanted());
    // an M2 with its engine off: 999 hPa of oil in 999 hPa of air
    assert(p.reply(0x03E7, 1000) && !p.view().now.valid);
    p.air(air, 1100);
    look(p, 1200, 0, 0);
    assert(p.view().now.valid && p.view().now.number == 0 && !p.view().lowest.valid && !p.view().highest.valid);
}

static void running() {
    Pressure p;
    install(p);
    p.air(air, 900);
    look(p, 1000, 700, 0);
    // the peak of a start counts, the low pressure before it does not
    look(p, 1300, 700, 1200);
    look(p, 1600, 900, 0x153C);
    assert(p.view().highest.number == 444 && !p.view().lowest.valid);
    for (uint64_t ms = 1900; ms <= 12000; ms += 300) look(p, ms, 700, ms < 9000 ? 2816 : 3400);
    assert(p.view().now.number == 240 && p.view().lowest.number == 182 && p.view().highest.number == 444);
    // the pressure falls before the engine speed does, and that is no lowest value
    look(p, 12300, 700, 1800);
    look(p, 12600, 600, 1010);
    for (uint64_t ms = 12900; ms <= 14700; ms += 300) look(p, ms, 600, 1000);
    look(p, 15000, 0, 1000);
    assert(p.view().lowest.number == 182);
    for (uint64_t ms = 15300; ms <= 24000; ms += 300) look(p, ms, 700, 3400);
    assert(p.view().lowest.number == 182);
    p.tick(26600);
    assert(!p.view().now.valid && p.view().lowest.number == 182);
    assert(!p.reply(0x8000, 26700) && !p.reply(0x7FFF, 26700) && !p.view().now.valid);
    p.refuse();
    assert(!p.wanted());
    install(p);
    assert(!p.view().lowest.valid && p.wanted());
}

// what the driver saw first counts, and one bad air pressure does not blank the gauge
static void airPressure() {
    Pressure p;
    install(p);
    look(p, 1300, 800, 5500);
    assert(!p.view().now.valid);
    p.air(25600, 1500);
    look(p, 1600, 800, 0);
    assert(p.view().now.number == 450 && p.view().highest.number == 450);
    p.air(0xFFFF, 1700);
    look(p, 1900, 800, 3000);
    assert(p.view().highest.number == 450 && p.view().now.number == 200);
    look(p, 1500 + 120001, 800, 3000);
    assert(!p.view().now.valid);
}

int main() {
    standing();
    running();
    airPressure();
    const Value half = {400, true}, none = {400, false};
    assert(Scale(false).level(half, 48) == 24 && Scale(true).level(half, 48) == 23 && !Scale(false).level(none, 48));
    puts("Modo Sovietico oil pressure verified");
}
