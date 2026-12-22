// SPDX-License-Identifier: GPL-3.0-only
// verify interval priority, speed scales, timing and installed digits
#include "apps/acceleration-timer/gauges/gauges.hpp"
#include <assert.h>

using namespace sport_page;

static void drive() {
    Timer t;
    SportData d = SportData();
    AccelerationState state = AccelerationState();
    t.select(state, d);
    assert(t.at(202) == 55750 && t.at(204) == 55762);
    assert(t.at(206) == 55773 && t.at(225) == 55785 && t.at(228) == 55797);
    for (unsigned ms = 0; ms <= 1000; ms += 200) acceleration_sample(&state, ms, 0, true);
    t.select(state, d);
    assert(state.armed && t.at(202) == 55740 && t.at(204) == 55752 && t.at(209) == 55612);
    for (unsigned n = 1; n <= 25; ++n) acceleration_sample(&state, 1000+200*n, 4*n, true);
    t.select(state, d);
    assert(t.at(200) == 55600 && t.at(201) == 55606 && t.at(225) == 55780 && t.at(229) == 55803);
    for (unsigned n = 1; n <= 34; ++n) {
        acceleration_sample(&state, 6000+200*n, 100+2*n, true);
        if (n == 5 || n == 10) {
            t.select(state, d);
            assert(t.at(200) == 55602 && t.at(201) == 55608);
        }
    }
    d.kmh = 168;
    d.valid = SPORT_KMH;
    t.select(state, d);
    assert(t.at(200) == 55601 && t.at(201) == 55607);
    assert(t.at(202) == 55746 && t.at(204) == 55760 && t.at(206) == 55771);
    assert(t.at(214) == 55655 && t.at(222) == 55719);
    assert(t.at(213) == 55651 && t.at(215) == 55660);
    for (unsigned n = 35; n <= 50; ++n) acceleration_sample(&state, 6000+200*n, 100+2*n, true);
    t.select(state, d);
    assert(t.at(202) == 55741 && t.at(203) == 55740 && t.at(233) == 55775 && t.at(238) == 55799);
    acceleration_sample(&state, 16200, 70, true);
    acceleration_sample(&state, 16400, 93, true);
    acceleration_expire(&state, 17051);
    t.select(state, d);
    assert(t.at(202) == 55750 && t.at(204) == 55762 && t.at(241) == 55778);
}

int main() {
    drive();
    for (int valid = 0; valid <= 1; ++valid) {
        AccelerationState state = AccelerationState();
        AccelerationRun *run = &state.runs[ACC_80_120];
        acceleration_sample(&state, 100, 79, 1);
        acceleration_sample(&state, 300, 115, 1);
        acceleration_sample(&state, 299, 351, valid);
        assert(run->phase == ACC_RUNNING);
        acceleration_sample(&state, 300, 351, valid);
        acceleration_sample(&state, 500, 120, 1);
        assert(run->reason == (valid ? ACC_RANGE : ACC_MISSING) && !run->best_ms);
    }
    SportData data = SportData();
    data.valid = SPORT_KMH;
    Timer speed;
    for (int kmh = 350; kmh <= 351; ++kmh) {
        data.kmh = kmh;
        speed.select(AccelerationState(), data);
        assert(speed.at(206) == (kmh == 350 ? 55763u : 55773u));
        assert(speed.at(216) == (kmh == 350 ? 55674u : 55668u));
    }
    AccelerationState miles = AccelerationState();
    acceleration_units(&miles, 1);
    data.kmh = 100;
    speed.select(miles, data);
    assert(speed.at(200) == 55603 && speed.at(201) == 55609);
    assert(speed.at(206) == 55765 && speed.at(207) == 55769 && speed.at(216) == 55674);
    miles.runs[ACC_QUARTER].phase = ACC_RUNNING;
    speed.select(miles, data);
    assert(speed.at(200) == 55605 && speed.at(201) == 55611);
    assert(speed.at(212) == 55637 && speed.at(220) == 55701);
    Timer t;
    t.elapsed(9949, false);
    assert(t.at(202) == 55749 && t.at(203) == 55751 && t.at(204) == 55761);
    t.elapsed(9950, false);
    assert(t.at(202) == 55741 && t.at(203) == 55740 && t.at(204) == 55762 && t.at(205) == 55752);
    t.elapsed(119950, false);
    assert(t.at(202) == 55749 && t.at(203) == 55749 && t.at(205) == 55761);
    t.result(225, 55775, 120000);
    assert(t.at(225) == 55775 && t.at(226) == 55777 && t.at(227) == 55776 && t.at(228) == 55787);
}
