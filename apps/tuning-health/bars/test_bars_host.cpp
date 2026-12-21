// SPDX-License-Identifier: GPL-3.0-only
// target positions, pairing, refusal and unit changes on the Health bars
#include "apps/tuning-health/bars/bars.hpp"
#include <assert.h>

using sport_page::Models;

static HealthState sample() {
    HealthState state = HealthState();
    const int values[] = {221*256, 225*256, 181*200, 190*200, 3441, 3400, 42*4, 100*256};
    for (unsigned i = 0; i < HEALTH_OIL; ++i) assert(health_value(&state, i, values[i], 1000));
    SportData data = {0, 0, 0, 96, 108, SPORT_OIL | SPORT_COOLANT};
    health_sample(&state, &data, 1000);
    return state;
}

static void preview() {
    Models m;
    m.select(sample(), units::metric_units());
    const unsigned expected[] = {
        55000, 55004,
        55011, 55012, 55027, 55021, 55041, 55038, 55053, 55047, 55040, 55036, 55052, 55046, 55192, 55274,
        55011, 55018, 55011, 55036, 55045, 55037, 55045, 55046, 55047, 55047, 55203, 55306,
        55014, 55018, 55026, 55039, 55044, 55052, 55037, 55036, 55052, 55048, 55181, 55240,
        55090, 55092, 55099, 55096, 55088, 55089, 55094, 55097, 55099, 55312
    };
    assert(sizeof expected == sizeof m.ids);
    for (unsigned i = 0; i < sizeof expected/sizeof(unsigned); ++i) assert(m.ids[i] == expected[i]);
}

static void limits() {
    Models m;
    HealthState state = sample();
    health_value(&state, HEALTH_BOOST_TARGET, 65535, 1000);
    health_value(&state, HEALTH_CHARGE, 60*4, 1000);
    const units::Choice mixed = {false, true, false, true, units::per_100km};
    m.select(state, mixed);
    assert(m.at(31) == 55003 && m.at(32) == 55005 && m.at(80) == 55313);
    assert(m.at(33) == 55018 && m.at(34) == 55011 && m.at(45) == 55192);
    assert(m.at(41) >= 55062 && m.at(41) < 55088 && m.at(71) == 55140);
    health_value(&state, HEALTH_RAIL_TARGET, 42000, 1601);
    health_refuse(&state, HEALTH_LAMBDA);
    m.select(state, units::metric_units());
    assert(m.at(53) == 55046 && m.at(58) == 55311);
    assert(m.at(59) == 55025 && m.at(60) == 55024 && m.at(61) == 55023 && m.at(69) == 55170);
}

int main() {
    preview();
    limits();
    Models m;
    HealthState state = sample();
    health_sample(&state, 0, 32000);
    m.select(state, units::metric_units());
    Models blank;
    blank.select(HealthState(), units::metric_units());
    for (unsigned i = 31; i <= 80; ++i) assert(m.at(i) == blank.at(i));
    assert(m.at(45) == 55170 && m.at(46) == 55210 && m.at(33) == 55020 && m.at(71) == 55098);
}
