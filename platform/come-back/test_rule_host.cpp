// SPDX-License-Identifier: GPL-3.0-only
// every way a page can go and whether it may ask for the screen again
#include "platform/come-back/rule.hpp"
#include <assert.h>
#include <stdio.h>

using come_back::Rule;

enum { drive = 5, reverse = 2, on = 1, off = 2 };

// on the page, then reverse: the picture comes 400 ms before the gear
static Rule reversing() {
    Rule r;
    r.gear(drive, 500);
    r.visible(true, 1000);
    r.focus(true, 1000);
    r.focus(false, 20000);
    r.visible(false, 20000);
    r.gear(reverse, 20400);
    r.parking(on, 20500);
    return r;
}

static bool asks(Rule& r, uint64_t from, uint64_t to) {
    for (uint64_t now = from; now <= to; now += 100)
        if (r.due(now)) return true;
    return false;
}

static void comes_back() {
    Rule r = reversing();
    assert(!asks(r, 20500, 60000));
    r.gear(drive, 60000);
    // the picture stays a moment longer than the gear
    assert(!r.pending(60000));
    r.parking(off, 62000);
    r.visible(true, 62300);
    assert(r.pending(62300) && !r.due(62900) && r.due(63000));
    // the page is back: never again without another turn
    r.focus(true, 63200);
    assert(!asks(r, 63300, 80000));
    r.focus(false, 90000);
    assert(!asks(r, 90000, 100000));
    // the next time as well, now with the gear first
    r.focus(true, 100000);
    r.gear(reverse, 110000);
    r.focus(false, 110300);
    r.gear(drive, 115000);
    assert(asks(r, 115100, 120000));
}

static void stays_away() {
    // iDrive gives the page back itself
    Rule given = reversing();
    given.gear(drive, 30000);
    given.parking(off, 30100);
    given.visible(true, 30200);
    given.focus(true, 30300);
    assert(!asks(given, 30300, 40000));
    // the driver is somewhere else: nothing shows the page
    Rule elsewhere = reversing();
    elsewhere.gear(drive, 30000);
    elsewhere.parking(off, 30100);
    assert(!asks(elsewhere, 30100, 60000));
    // and the page beside the menu later on is the driver's own way
    elsewhere.visible(true, 60000);
    assert(!asks(elsewhere, 60000, 70000));
    // left with BACK long before reversing, or while the picture was up
    Rule before;
    before.focus(true, 1000);
    before.focus(false, 10000);
    before.gear(reverse, 12100);
    before.gear(drive, 15000);
    assert(!asks(before, 15000, 25000));
    Rule during = reversing();
    during.focus(true, 25000);
    during.focus(false, 30000);
    during.gear(drive, 35000);
    during.parking(off, 35000);
    assert(!asks(during, 35000, 45000));
    // parked for longer than anybody waits
    Rule parked = reversing();
    parked.gear(drive, 700000);
    parked.parking(off, 700000);
    parked.visible(true, 700000);
    assert(!asks(parked, 700000, 710000));
}

// BACK after iDrive gave the page back is the driver's own choice
static void obeys_back() {
    // lost for a moment before the gear, so BACK after parking counts as the choice of the driver
    Rule moment;
    moment.visible(true, 1000);
    moment.focus(true, 1000);
    moment.focus(false, 10000);
    moment.focus(true, 10400);
    moment.gear(reverse, 11000);
    moment.gear(drive, 15000);
    moment.focus(false, 16000);
    assert(!asks(moment, 16000, 26000));
    // given back at once after a short turn, then BACK while the sensors are still on
    Rule quick;
    quick.visible(true, 1000);
    quick.focus(true, 1000);
    quick.gear(reverse, 9900);
    quick.focus(false, 10000);
    quick.parking(on, 10200);
    quick.gear(drive, 11000);
    quick.focus(true, 11100);
    quick.focus(false, 11600);
    quick.parking(off, 11800);
    assert(!asks(quick, 11800, 21000));
}

static void again_in_reverse() {
    // R, D and R again before the picture went: it counts from the last time
    Rule r = reversing();
    r.gear(drive, 30000);
    r.parking(off, 30000);
    r.visible(true, 30200);
    r.gear(reverse, 30500);
    r.visible(false, 30600);
    assert(!asks(r, 30600, 40000));
    r.gear(drive, 40000);
    r.visible(true, 40200);
    assert(asks(r, 40200, 45000));
    // nobody ever reported parking
    Rule none;
    none.focus(true, 1000);
    none.focus(false, 2000);
    none.visible(true, 2000);
    assert(!asks(none, 2000, 20000));
}

int main() {
    comes_back();
    stays_away();
    obeys_back();
    again_in_reverse();
    puts("Return after parking passed");
}
