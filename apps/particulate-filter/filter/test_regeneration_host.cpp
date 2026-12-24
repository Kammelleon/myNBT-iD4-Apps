// SPDX-License-Identifier: GPL-3.0-only
// regenerations as owners recorded them: a clean one, a word taken back, a cold one in town, a garage and a motorway
#include "apps/particulate-filter/filter/test_drive.hpp"
#include <stdio.h>

static void clean() {
    Drive d(241600);
    assert(d.r.state() == Regeneration::waiting);
    d.go(20, false, 312);
    assert(d.r.state() == Regeneration::idle && !d.r.timed());
    d.go(600, true, 612);
    assert(d.r.state() == Regeneration::running && d.r.whole() && d.r.seconds() == 598);
    d.metres = 0;
    d.go(4, true, 600);
    // the success is when the distance was first low, not when the second answer proved it
    assert(d.r.state() == Regeneration::completed && d.r.timed() && d.r.whole() && d.r.seconds() == 600);
    // the word stays up for a while: no second regeneration
    d.go(60, true, 520);
    assert(d.r.state() == Regeneration::completed && d.r.seconds() == 600);
    d.go(500, false, 330);
    assert(d.r.state() == Regeneration::completed);
    d.go(120, false, 330);
    assert(d.r.state() == Regeneration::idle && !d.r.timed());
}

// the word is up for less than a minute, the exhaust stays at 640 degrees for eleven
static void wordTakenBack() {
    Drive d(400000);
    d.go(10, false, 350);
    d.go(50, true, 560);
    d.go(600, false, 640);
    assert(d.r.state() == Regeneration::running && d.r.seconds() == 648);
    d.metres = 0;
    d.go(4, false, 480);
    assert(d.r.state() == Regeneration::completed && d.r.whole() && d.r.seconds() == 650);
}

static void town() {
    Drive d(210000);
    d.go(10, false, 300);
    d.go(200, true, 597);
    // a dip at the lights is not the end, three cold minutes without the word are
    d.go(170, false, 236);
    assert(d.r.state() == Regeneration::running && d.r.seconds() == 198);
    d.go(100, false, 560);
    d.go(184, false, 236);
    assert(d.r.state() == Regeneration::stopped && d.r.timed() && d.r.seconds() == 468);
    d.go(100, true, 590);
    assert(d.r.state() == Regeneration::running && d.r.whole() && d.r.seconds() == 98);
}

static void garage() {
    Drive d(300000);
    d.go(300, true, 306);
    assert(d.r.state() == Regeneration::running && !d.r.whole());
    // the lock counts although the filter is still hot
    d.go(4, false, 620, true);
    assert(d.r.state() == Regeneration::locked && !d.r.timed());
    d.go(4, false, 306);
    assert(d.r.state() == Regeneration::idle);
}

// a full load heats the exhaust as much as a regeneration does
static void motorway() {
    Drive d(100000);
    d.go(4, false, 380);
    d.go(1200, false, 610);
    assert(d.r.state() == Regeneration::idle);
    // opened while it is hot, the page cannot tell a load from a regeneration whose word has gone
    Drive late(286000);
    late.go(400, false, 640);
    assert(late.r.state() == Regeneration::unsure && !late.r.timed());
    late.metres = 0;
    late.go(4, false, 600);
    assert(late.r.state() == Regeneration::completed && !late.r.timed());
    Drive cooled(286000);
    cooled.go(60, false, 640);
    cooled.go(4, false, 400);
    assert(cooled.r.state() == Regeneration::idle);
}

int main() {
    clean();
    wordTakenBack();
    town();
    garage();
    motorway();
    puts("Regenerations followed");
}
