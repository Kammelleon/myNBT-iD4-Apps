// SPDX-License-Identifier: GPL-3.0-only
// target positions, pairing, refusal and unit changes on the Health bars
#include "apps/tuning-health/style.hpp"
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
    m.select(sample(), units::resolve(units::metric, units::Car()));
    const unsigned expected[] = {
        55000, 55004,
        55026, 55037, 55036, 55021, 55085, 55082, 55096, 55091, 55192, 55274,
        55011, 55018, 55011, 55080, 55089, 55081, 55203, 55306,
        55025, 55043, 55039, 55083, 55088, 55095, 55181, 55240,
        55107, 55109, 55116, 55113, 55105, 55106, 55111, 55114, 55116, 55312
    };
    assert(sizeof expected == sizeof m.ids);
    for (unsigned i = 0; i < sizeof expected/sizeof(unsigned); ++i) assert(m.ids[i] == expected[i]);
}

static void limits() {
    Models m;
    HealthState state = sample();
    health_value(&state, HEALTH_BOOST_TARGET, 65535, 1000);
    health_value(&state, HEALTH_CHARGE, 60*4, 1000);
    m.select(state, units::resolve(units::imperial, units::Car()));
    assert(m.at(31) == 55003 && m.at(32) == 55005 && m.at(68) == 55313);
    assert(m.at(33) == 55046 && m.at(34) == 55053 && m.at(41) == 55192);
    assert(m.at(59) == 55132);
    const units::Car car = {1, 1, 1, 1, 3, true};
    m.select(state, units::resolve(units::automatic, car));
    assert(m.at(31) == 55001 && m.at(32) == 55005 && m.at(33) == 55046 && m.at(59) == 55132);
    health_value(&state, HEALTH_RAIL_TARGET, 42000, 1601);
    health_refuse(&state, HEALTH_LAMBDA);
    m.select(state, units::metric_units());
    assert(m.at(43) == 55011 && m.at(50) == 55311);
    assert(m.at(51) == 55022 && m.at(52) == 55023 && m.at(53) == 55024 && m.at(57) == 55170);
    health_value(&state, HEALTH_RAIL, 36200, 1601);
    m.select(state, units::metric_units());
    assert(m.at(43) == 55046 && m.at(44) == 55053);
    m.comparison(0, HealthComparison(), 0, 200);
    assert(m.at(33) == 55020);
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
    for (unsigned i = 31; i <= 68; ++i) assert(m.at(i) == blank.at(i));
    assert(m.at(41) == 55170 && m.at(42) == 55210 && m.at(33) == 55020 && m.at(59) == 55115);
}
