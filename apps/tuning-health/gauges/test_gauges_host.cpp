// SPDX-License-Identifier: GPL-3.0-only
// Health in psi and Fahrenheit: shown values converted, backdrops relabelled, bars left on their metric ranges
#include "apps/tuning-health/style.hpp"
#include <assert.h>
#include <stdio.h>

using namespace sport_page;

static void targets() {
    Models m;
    m.unit = units::metric_units();
    HealthComparison row = HealthComparison();
    const HealthSpan span = {0, 180}, whole = {0, 200};
    row.target_status = HEALTH_FRESH;
    for (int step = -1; step <= 37; ++step) {
        row.target = step*5;
        m.comparison(0, row, span);
        assert(m.at(51) == unsigned(55055 + (step < 0 ? 0 : step > 36 ? 36 : step)));
        assert(m.at(55) == 55110);
    }
    row.target_status = HEALTH_STALE;
    m.comparison(0, row, span);
    assert(m.at(51) == 55054 && m.at(64) == 55242);
    row.actual_status = row.target_status = HEALTH_FRESH;
    row.actual = row.target = 100;
    m.unit.psi = true;
    m.comparison(0, row, whole);
    assert(m.at(51) == 55073 && m.at(54) == 55138 && m.at(55) == 55134 && m.at(64) == 55269);
}

static void warnings() {
    HealthState state = HealthState();
    Models m;
    assert(health_value(&state, HEALTH_AMBIENT, 25600, 1000));
    assert(health_value(&state, HEALTH_BOOST_TARGET, 65535, 1000));
    assert(health_value(&state, HEALTH_BOOST, 61696, 1000));
    m.select(state, units::metric_units());
    assert(m.at(81) == 55093 && m.at(54) < 55700);
    assert(health_value(&state, HEALTH_BOOST, 40000, 1100));
    m.select(state, units::metric_units());
    assert(m.at(81) == 55093 && m.at(54) >= 55700);
    health_refuse(&state, HEALTH_LAMBDA);
    health_refuse(&state, HEALTH_LAMBDA_TARGET);
    m.select(state, units::metric_units());
    assert(m.at(61) == 55112 && m.at(68) == 55243 && m.at(53) == 55054);
}

// four digits around the center of the ring, a lambda without a target, and nothing in red
static void diesel() {
    HealthState state = HealthState();
    state.diesel = 1;
    assert(health_value(&state, HEALTH_RAIL, 1180*200, 1000));
    assert(health_value(&state, HEALTH_RAIL_TARGET, 1250*200, 1000));
    assert(health_value(&state, HEALTH_LAMBDA, 7578, 1000));
    health_refuse(&state, HEALTH_LAMBDA_TARGET);
    Models m;
    m.select(state, units::metric_units());
    assert(m.at(31) == 55380 && m.at(32) == 55384);
    assert(m.at(59) == 55134 && m.at(58) == 55134 && m.at(57) == 55141 && m.at(82) == 55133);
    assert(m.at(65) == 55356 && m.at(66) == 55304 && m.at(52) == 55073);
    assert(m.at(62) == 55114 && m.at(61) == 55108 && m.at(60) == 55105);
    assert(m.at(67) == 55210 && m.at(68) == 55210 && m.at(53) == 55054);
    assert(health_value(&state, HEALTH_RAIL, 320*200, 1100));
    m.select(state, units::metric_units());
    assert(m.at(59) == 55103 && m.at(58) == 55102 && m.at(57) == 55100 && m.at(82) == 55111);
}

int main() {
    warnings();
    targets();
    diesel();
    HealthState state = HealthState();
    state.values[HEALTH_OIL].valid = 1;
    state.values[HEALTH_OIL].units = 100;
    Models metric, imperial;
    const units::Car car = {1, 1, 1, 1, 3, true};
    metric.select(state, units::resolve(units::metric, car));
    imperial.select(state, units::resolve(units::imperial, car));
    assert(metric.at(31) == 55000 && metric.at(32) == 55004);
    assert(imperial.at(31) == 55003 && imperial.at(32) == 55005);
    // 100 C oil is 212 F on the same bar level
    assert(imperial.at(73) == 55642 && imperial.at(74) == 55641 && imperial.at(75) == 55642);
    assert(imperial.at(76) == metric.at(76));
    // rail pressure stays in bar
    assert(imperial.shown(0, 100) == 1450 && imperial.shown(0, -20) == -290 && imperial.shown(1, 100) == 100);
    imperial.select(state, units::resolve(units::automatic, car));
    assert(imperial.at(31) == 55001 && imperial.at(73) == metric.at(73));
    imperial.actual(54, 55100, Models::Reading(-256, true), HEALTH_FRESH);
    assert(imperial.at(56) == 55125 && imperial.at(55) == 55148 && imperial.at(54) == 55149);
    imperial.target(63, Models::Reading(1600, true), HEALTH_FRESH);
    assert(imperial.at(63) == 55210 && imperial.at(64) == 55270);
    puts("Health in psi and Fahrenheit passed");
}
