// SPDX-License-Identifier: GPL-3.0-only
// verify the foreground interval, both speed bars and the elapsed and result digits
#include "apps/acceleration-timer/bars/bars.hpp"
#include <assert.h>

using namespace sport_page;

static Timer shown(const AccelerationState& state, int kmh) {
    SportData data = SportData();
    data.valid = SPORT_KMH;
    data.kmh = kmh;
    Timer t;
    t.select(state, data);
    return t;
}

static void bars(Timer t, unsigned scale, unsigned lit) {
    assert(t.at(202) == 55604+scale && t.at(203) == 55610+scale && t.at(204) == 55616+scale);
    for (unsigned i = 0; i < 8; ++i) {
        const unsigned state = lit > 6*i+6 ? 7 : lit > 6*i ? lit-6*i : 0;
        assert(t.at(205+i) == 55622 + 8*i + state);
        assert(t.at(213+i) == 55686 + 8*i + state);
    }
}

static Timer drive() {
    AccelerationState state = AccelerationState();
    for (unsigned ms = 0; ms <= 1000; ms += 200) acceleration_sample(&state, ms, 0, true);
    assert(state.armed && shown(state, 0).at(221) == 55750 && shown(state, 0).at(223) == 55762);
    for (unsigned n = 1; n <= 25; ++n) acceleration_sample(&state, 1000+200*n, 4*n, true);
    bars(shown(state, 100), 0, 48);
    for (unsigned n = 1; n <= 50; ++n) {
        acceleration_sample(&state, 6000+200*n, 100+2*n, true);
        if (n == 5) bars(shown(state, 110), 2, 36);
        if (n == 25) bars(shown(state, 150), 1, 24);
    }
    Timer t = shown(state, 200);
    bars(t, 1, 48);
    assert(t.at(221) == 55751 && t.at(222) == 55750 && t.at(223) == 55772 && t.at(224) == 55762);
    assert(t.at(225) == 55773 && t.at(226) == 55773 && t.at(227) == 55775);
    assert(t.at(228) == 55790 && t.at(232) == 55813 && t.at(237) == 55786 && t.at(241) == 55809);
    assert(t.at(244) == 55788 && t.at(248) == 55811);
    acceleration_sample(&state, 16200, 70, true);
    acceleration_sample(&state, 16400, 93, true);
    acceleration_expire(&state, 17051);
    Timer aborted = shown(state, 93);
    assert(aborted.at(221) == 55760 && aborted.at(222) == 55761 && aborted.at(223) == 55772);
    assert(aborted.at(224) == 55772 && aborted.at(244) == 55788 && aborted.at(248) == 55811);
    return t;
}

static void imperial() {
    AccelerationState state = AccelerationState();
    acceleration_units(&state, 1);
    Timer t = shown(state, 100);
    assert(t.at(200) == 55602 && t.at(201) == 55603 && t.at(225) == 55775 && t.at(226) == 55779);
    bars(t, 3, 48);
    state.runs[ACC_100_200].phase = ACC_RUNNING;
    bars(shown(state, 90), 4, 0);
    bars(shown(state, 153), 4, 24);
    bars(shown(state, 210), 4, 48);
    state.runs[ACC_100_200].phase = ACC_WAITING;
    state.runs[ACC_QUARTER].phase = ACC_RUNNING;
    bars(shown(state, 129), 5, 24);
}

int main() {
    Timer t;
    t.select(AccelerationState(), SportData());
    bars(t, 0, 0);
    assert(t.at(221) == 55760 && t.at(222) == 55761 && t.at(223) == 55772 && t.at(224) == 55772);
    assert(t.at(225) == 55783 && t.at(231) == 55807 && t.at(235) == 55830);
    assert(shown(AccelerationState(), 351).at(225) == 55783);
    t.elapsed(9949, false);
    assert(t.at(221) == 55759 && t.at(222) == 55761 && t.at(223) == 55771);
    t.elapsed(9950, false);
    assert(t.at(221) == 55751 && t.at(222) == 55750 && t.at(224) == 55762);
    t.elapsed(119950, false);
    assert(t.at(221) == 55759 && t.at(222) == 55759 && t.at(224) == 55771);
    t.result(228, 55785, 120000);
    assert(t.at(228) == 55785 && t.at(229) == 55787 && t.at(230) == 55786 && t.at(231) == 55797);
    drive();
    imperial();
}
