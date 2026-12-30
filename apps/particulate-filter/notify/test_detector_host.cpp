// SPDX-License-Identifier: GPL-3.0-only
// when a regeneration is told: the signals, the fallback, the two readings, once per regeneration, the looks
#include "apps/particulate-filter/notify/detector.hpp"
#include "apps/particulate-filter/notify/looks.hpp"
#include <assert.h>

using namespace regeneration_notice;

static Reading reading(Answer running, Answer requested = no, int celsius = 300) {
    const Reading r = {running, requested, true, celsius};
    return r;
}

static void twoReadings() {
    Detector d;
    assert(!d.read(reading(yes), 1000));
    assert(!d.read(reading(yes), 2400));
    assert(d.read(reading(yes), 2500));
    assert(!d.read(reading(yes), 9000));
    Detector broken;
    assert(!broken.read(reading(yes), 1000) && !broken.read(reading(no), 2000) && !broken.read(reading(yes), 2600));
    Detector apart;
    apart.read(reading(yes), 1000);
    apart.newLook();
    assert(!apart.read(reading(yes), 40000));
}

// the request and the temperature count only when the unit refuses the state
static void fallback() {
    Detector running;
    assert(!running.read(reading(no, yes, 700), 1000) && !running.read(reading(no, yes, 700), 3000));
    Detector cold;
    assert(!cold.read(reading(refused, yes, 499), 1000) && !cold.read(reading(refused, yes, 499), 3000));
    Detector unasked;
    assert(!unasked.read(reading(refused, no, 700), 1000) && !unasked.read(reading(refused, no, 700), 3000));
    Detector blind;
    Reading r = reading(refused, yes, 700);
    r.temperature_known = false;
    assert(!blind.read(r, 1000) && !blind.read(r, 3000));
    Detector hot;
    assert(!hot.read(reading(refused, yes, 500), 1000) && hot.read(reading(refused, yes, 500), 3000));
}

static bool tells(Detector& d, uint64_t ms) {
    d.newLook();
    const bool early = d.read(reading(yes), ms);
    return d.read(reading(yes), ms + 1500) || early;
}

static void armedAgain() {
    Detector d;
    assert(tells(d, 1000));
    for (uint64_t ms = 10000; ms <= 69000; ms += 29500) d.read(reading(no), ms);
    assert(!tells(d, 80000));
    d.read(reading(no), 100000);
    d.read(reading(no), 130000);
    d.read(reading(no), 160000);
    assert(tells(d, 190000));
    // a request keeps it from arming
    for (uint64_t ms = 200000; ms <= 300000; ms += 30000) d.read(reading(no, yes), ms);
    assert(!tells(d, 330000));
    // nor do two readings far apart with nothing between
    d.read(reading(no), 400000);
    d.read(reading(no), 900000);
    assert(!tells(d, 901000));
}

static void engineStood() {
    Detector d;
    assert(tells(d, 1000));
    d.engine(false, 10000);
    d.engine(true, 309000);
    assert(!tells(d, 310000));
    d.engine(false, 400000);
    d.engine(false, 500000);
    d.engine(true, 700000);
    assert(tells(d, 701000));
}

static void looks() {
    Looks l;
    assert(!l.on(1000, false));
    assert(l.on(2000, true) && l.on(13999, true) && !l.on(14000, true));
    assert(!l.on(33999, true) && l.on(34000, true));
    l.done(35000);
    assert(!l.on(54999, true) && l.on(55000, true));
    assert(!l.on(56000, false));
}

int main() {
    twoReadings();
    fallback();
    armedAgain();
    engineStood();
    looks();
    return 0;
}
