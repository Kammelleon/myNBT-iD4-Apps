// SPDX-License-Identifier: GPL-3.0-only
// the Classic timer through a run, a lost signal and a change of units
#include "apps/acceleration-timer/classic/classic.hpp"
#include <assert.h>

using namespace sport_page;

static void drive() {
    AccelerationState state = AccelerationState();
    Timer t;
    SportData data = {0, 0, 0, 0, 0, SPORT_KMH};
    t.select(state, SportData());
    assert(t.at(31) == 55000 && t.at(32) == 55001 && t.at(43) == 55076);
    assert(!strcmp(t.texts[Timer::speed_value], "-") && !strcmp(t.texts[Timer::last_times], "-"));
    for (unsigned ms = 0; ms <= 1000; ms += 200) acceleration_sample(&state, ms, 0, true);
    t.select(state, data);
    assert(state.armed && t.at(32) == 55065 && t.at(40) == 55077);
    assert(t.at(41) == 55066 && t.at(42) == 55078 && t.at(43) == 55066);
    for (unsigned n = 1; n <= 17; ++n) acceleration_sample(&state, 1000 + 200*n, 4*n, true);
    data.kmh = 68;
    t.select(state, data);
    assert(t.at(41) == 55069 && t.at(43) == 55070);
    assert(!strcmp(t.texts[Timer::interval], "0 - 100") && !strcmp(t.texts[Timer::speed_value], "68"));
    for (unsigned n = 18; n <= 25; ++n) acceleration_sample(&state, 1000 + 200*n, 4*n, true);
    data.kmh = 100;
    t.select(state, data);
    assert(t.at(41) == 55071 && t.at(43) == 55066);
    assert(!strcmp(t.texts[Timer::last_times], "5.0") && !strcmp(t.texts[Timer::best_times], "5.0"));
    acceleration_expire(&state, 6700);
    t.select(state, SportData());
    assert(t.at(40) == 55077 && t.at(41) == 55077 && t.at(42) == 55077 && t.at(43) == 55076);
    assert(!strcmp(t.texts[Timer::last_times], "5.0") && !strcmp(t.texts[Timer::speed_value], "-"));
}

static void intervals() {
    Timer t;
    AccelerationState state = AccelerationState();
    SportData data = {0, 150, 0, 0, 0, SPORT_KMH};
    AccelerationRun& run = state.runs[ACC_100_200];
    run.phase = ACC_RUNNING;
    run.elapsed_ms = 9950;
    run.last_ms = 120000;
    run.best_ms = 13750;
    t.select(state, data);
    const char* const words[] = {"100", "125", "150", "175", "200", "150", "km/h", "Speed", "100 - 200",
        "km/h", "s", "Last", "Best", "0 - 100", "100 - 200", "80 - 120", "-", "120.0", "-", "-", "13.8", "-"};
    for (unsigned i = 0; i < Timer::words; ++i) assert(!strcmp(t.texts[i], words[i]));
    assert(t.at(35) == 55001 + 3*8 + 6 && t.at(36) == 55001 + 4*8);
    assert(t.at(40) == 55067 && t.at(41) == 55066 && t.at(43) == 55066);
    run.elapsed_ms = 120000;
    data.kmh = 351;
    t.select(state, data);
    assert(t.at(40) == 55075 && t.at(41) == 55075 && t.at(43) == 55075);
    assert(!strcmp(t.texts[Timer::speed_value], "-") && t.at(32) == 55001);
    acceleration_units(&state, 1);
    data.kmh = 100;
    t.select(state, data);
    assert(!strcmp(t.texts[Timer::interval], "0 - 60") && !strcmp(t.texts[Timer::speed_unit], "mph"));
    assert(!strcmp(t.texts[Timer::speed_value], "62") && !strcmp(t.texts[Timer::last_times + 1], "-"));
    run.phase = ACC_RUNNING;
    t.select(state, data);
    assert(!strcmp(t.texts[Timer::interval], "60 - 130") && !strcmp(t.texts[4], "140"));
    run.phase = ACC_WAITING;
    state.runs[ACC_QUARTER].phase = ACC_RUNNING;
    t.select(state, data);
    assert(!strcmp(t.texts[Timer::interval], "\xBC mile") && !*t.texts[Timer::interval_unit]);
    assert(!strcmp(t.texts[4], "160") && t.at(35) == 55001 + 3*8 + 1);
}

int main() {
    drive();
    intervals();
    puts("Classic Acceleration timing, speed and intervals passed");
}
