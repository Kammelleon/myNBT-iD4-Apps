// SPDX-License-Identifier: GPL-3.0-only
// verify interval priority, trace resampling, time scales and installed digits
#include "apps/acceleration-timer/page/timer.hpp"
#include <assert.h>

using namespace sport_page;

static void drive() {
    Timer t;
    SportData d = SportData();
    AccelerationState state = AccelerationState();
    t.select(state, d);
    assert(t.at(202) == 55605 && t.at(209) == 55027 && t.at(246) == 55832 && t.at(247) == 55843);
    for (unsigned ms = 0; ms <= 1000; ms += 200) acceleration_sample(&state, ms, 0, true);
    t.select(state, d);
    assert(t.at(202) == 55606 && t.at(206) == 55611 && t.at(215) == 55672);
    for (unsigned n = 1; n <= 25; ++n) acceleration_sample(&state, 1000+200*n, 4*n, true);
    t.select(state, d);
    assert(t.at(202) == 55609 && t.at(201) == 55602 && t.at(246) == 55716);
    for (unsigned n = 1; n <= 34; ++n) {
        acceleration_sample(&state, 6000+200*n, 100+2*n, true);
        if (n == 5 || n == 10) {
            t.select(state, d);
            assert(t.at(201) == 55604 && t.at(245) == 55710);
        }
    }
    d.kmh = 168;
    d.valid = SPORT_KMH;
    t.select(state, d);
    assert(t.at(201) == 55603 && t.at(202) == 55607 && t.at(244) == 55708);
    assert(t.at(203) == 55007 && t.at(206) == 55619 && t.at(209) == 55025);
    assert(t.at(212) == 55649 && t.at(213) == 55664 && t.at(214) == 55667);
    assert(t.at(215) == 55674 && t.at(233) == 55700 && t.at(234) == 55672);
    for (unsigned n = 35; n <= 50; ++n) acceleration_sample(&state, 6000+200*n, 100+2*n, true);
    t.select(state, d);
    assert(t.at(202) == 55609 && t.at(242) == 55688 && t.at(250) == 55721 && t.at(252) == 55854);
    acceleration_sample(&state, 16200, 70, true);
    acceleration_sample(&state, 16400, 93, true);
    acceleration_expire(&state, 17051);
    t.select(state, d);
    assert(t.at(202) == 55610 && t.at(203) == 55012 && t.at(206) == 55621 && t.at(254) == 55714);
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
        assert(speed.at(209) == (kmh == 350 ? 55017u : 55027u));
        assert(speed.at(212) == (kmh == 350 ? 55662u : 55622u));
    }
    Timer t;
    AccelerationRun run = AccelerationRun();
    const unsigned limits[] = {5000, 10000, 20000, 30000, 60000, 120000};
    for (unsigned i = 0; i < 6; ++i) {
        run.elapsed_ms = limits[i];
        t.chart(run, 0, 100, false);
        assert(t.at(214) == 55666+i);
    }
    t.elapsed(119950, false);
    assert(t.at(203) == 55002 && t.at(204) == 55003 && t.at(205) == 55001 && t.at(208) == 55611);
    t.result(246, 55711, 120000);
    assert(t.at(246) == 55831 && t.at(247) == 55833);
}
