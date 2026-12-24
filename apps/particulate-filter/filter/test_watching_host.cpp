// SPDX-License-Identifier: GPL-3.0-only
// regenerations that the page did not see in one piece
#include "apps/particulate-filter/filter/test_drive.hpp"
#include <stdio.h>

// only what was read counts: neither a stop of the engine nor a missing temperature is a cool minute
static void missing() {
    Drive d(300000);
    d.go(10, false, 300);
    d.go(16, true, 600);
    d.r.silence();
    d.ms += 15000;
    d.go(90, false, 310);
    assert(d.r.state() == Regeneration::running && !d.r.whole() && d.r.seconds() == 14);
    d.go(100, false, 310);
    assert(d.r.state() == Regeneration::stopped && d.r.seconds() == 14);
    // after a long stop nothing is left of the old one but the distance
    Drive parked(300000);
    parked.go(100, true, 600);
    parked.r.silence();
    parked.ms += 600000;
    parked.go(4, false, 90);
    assert(parked.r.state() == Regeneration::idle);
    parked.r.silence();
    parked.ms += 600000;
    parked.go(20, true, 500);
    assert(parked.r.state() == Regeneration::running && !parked.r.whole() && parked.r.seconds() == 18);
    // an engine that is switched off after a success does not make its time uncertain
    Drive home(300000);
    home.go(10, false, 300);
    home.go(100, true, 600);
    home.metres = 0;
    home.go(4, true, 600);
    home.ms += 30000;
    home.go(4, false, 200);
    assert(home.r.state() == Regeneration::completed && home.r.whole() && home.r.seconds() == 100);
}

// without the exhaust temperature only the unit's own words are left
static void blind() {
    Drive d(300000);
    d.go(10, false, 300);
    d.go(20, true, 600);
    d.blind = true;
    d.go(4, false, 0);
    assert(d.r.state() == Regeneration::unsure && !d.r.timed());
    d.go(400, false, 0);
    assert(d.r.state() == Regeneration::unsure);
    d.go(4, false, 0, true);
    assert(d.r.state() == Regeneration::locked);
    d.go(4, false, 0);
    assert(d.r.state() == Regeneration::unsure);
    d.blind = false;
    d.go(4, false, 300);
    assert(d.r.state() == Regeneration::idle);
}

static void answers() {
    Drive d(241600);
    d.go(10, false, 300);
    // one odd zero is no success
    const unsigned metres = d.metres;
    d.metres = 0;
    d.go(2, false, 300);
    d.metres = metres;
    d.go(6, false, 300);
    assert(d.r.state() == Regeneration::idle);
    // an engine that stops answering in the middle leaves the time open
    d.go(100, true, 600);
    d.r.silence();
    assert(d.r.state() == Regeneration::waiting && !d.r.timed());
    d.ms += 60000;  // nobody watched, so this minute is not in the time
    d.go(100, true, 600);
    assert(d.r.state() == Regeneration::running && !d.r.whole() && d.r.seconds() == 196);
    // a success that nobody saw running has no duration
    Drive late(90000);
    late.go(4, false, 200);
    late.metres = 0;
    late.go(4, false, 200);
    assert(late.r.state() == Regeneration::completed && !late.r.timed());
    // a unit that does not tell the distance
    Regeneration r;
    Report now(5000);
    now.active = true;
    r.feed(now);
    assert(r.state() == Regeneration::running && !r.whole());
}

int main() {
    missing();
    blind();
    answers();
    puts("Regenerations with gaps followed");
}
