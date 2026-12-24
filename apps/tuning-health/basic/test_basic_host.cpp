// SPDX-License-Identifier: GPL-3.0-only
// Health in psi and Fahrenheit: shown values converted, backdrops relabelled, bars left on their metric ranges
#include "apps/tuning-health/style.hpp"
#include <assert.h>
#include <stdio.h>

using namespace sport_page;

static void boostDifference() {
    HealthState state = HealthState();
    assert(health_value(&state, HEALTH_AMBIENT, 25600, 1000));
    assert(health_value(&state, HEALTH_BOOST, 56320, 1000));
    assert(health_value(&state, HEALTH_BOOST_TARGET, 57600, 1100));
    Models m;
    m.select(state, units::metric_units());
    assert(m.at(40) == 55032 && m.at(41) == 55027 && m.at(42) == 55043 && m.at(43) == 55037);
    const units::Car car = {1, 1, 1, 1, 3, true};
    m.select(state, units::resolve(units::automatic, car));
    assert(m.at(40) == 55030 && m.at(41) == 55034 && m.at(42) == 55043 && m.at(43) == 55037);
    assert(m.at(44) == 55123 && m.at(45) == 55231);
    assert(health_value(&state, HEALTH_BOOST_TARGET, 57600, 1601));
    m.select(state, units::resolve(units::imperial, car));
    assert(m.at(40) == 55037 && m.at(43) == 55038);
}

static void fourDigits() {
    HealthState state = HealthState();
    assert(health_value(&state, HEALTH_RAIL, 200 * 999, 1000));
    assert(health_value(&state, HEALTH_RAIL_TARGET, 200 * 1000, 1000));
    Models m;
    m.select(state, units::metric_units());
    assert(m.at(46) == 55010 && m.at(47) == 55010 && m.at(48) == 55629);
    assert(m.at(49) == 55027 && m.at(50) == 55027 && m.at(51) == 55663);
    assert(m.at(52) == 55028 && m.at(53) == 55037);
    assert(health_value(&state, HEALTH_RAIL, 200 * 7, 1100));
    m.select(state, units::metric_units());
    assert(m.at(46) == 55008 && m.at(47) == 55012 && m.at(48) == 55651);
    health_refuse(&state, HEALTH_RAIL);
    m.select(state, units::metric_units());
    assert(m.at(46) == 55016 && m.at(47) == 55015 && m.at(48) == 55652);
    m.select(HealthState(), units::metric_units());
    assert(m.at(46) == 55011 && m.at(47) == 55012 && m.at(48) == 55651 && m.at(51) == 55684);
}

// 1180 of 1250 bar is a difference, not a warning; lambda has no target and the page gives no verdict
static void diesel() {
    HealthState state = HealthState();
    state.diesel = 1;
    assert(health_value(&state, HEALTH_RAIL, 200 * 1180, 1000));
    assert(health_value(&state, HEALTH_RAIL_TARGET, 200 * 1250, 1000));
    assert(health_value(&state, HEALTH_LAMBDA, 7578, 1000));
    health_refuse(&state, HEALTH_LAMBDA_TARGET);
    Models m;
    m.select(state, units::metric_units());
    assert(m.at(31) == 55604 && m.at(90) == 55608 && m.at(82) == 55368);
    assert(m.at(46) == 55001 && m.at(47) == 55009 && m.at(48) == 55631);
    assert(m.at(49) == 55027 && m.at(50) == 55032 && m.at(51) == 55665);
    assert(m.at(52) == 55027 && m.at(53) == 55034 && m.at(54) == 55037 && m.at(56) == 55119 && m.at(57) == 55218);
    assert(m.at(58) == 55006 && m.at(59) == 55009 && m.at(60) == 55018 && m.at(68) == 55114);
    for (unsigned i = 61; i < 68; ++i) assert(m.at(i) == 55038);
    assert(m.at(69) == 55167);
}

int main() {
    boostDifference();
    fourDigits();
    diesel();
    HealthState state = HealthState();
    state.values[HEALTH_OIL].valid = 1;
    state.values[HEALTH_OIL].units = 100;
    Models metric, imperial;
    const units::Car car = {1, 1, 1, 1, 3, true};
    metric.select(state, units::resolve(units::metric, car));
    imperial.select(state, units::resolve(units::imperial, car));
    assert(metric.at(31) == 55000 && metric.at(90) == 55373);
    assert(imperial.at(31) == 55602 && imperial.at(90) == 55603);
    // 100 C oil is 212 F on the same bar level
    assert(imperial.at(74) == 55081 && imperial.at(75) == 55080 && imperial.at(76) == 55081);
    assert(imperial.at(77) == metric.at(77));
    // rail pressure stays in bar
    assert(imperial.shown(0, 100) == 1450 && imperial.shown(0, -20) == -290 && imperial.shown(1, 100) == 100);
    imperial.select(state, units::resolve(units::automatic, car));
    assert(imperial.at(31) == 55600 && imperial.at(74) == metric.at(74));
    puts("Health in psi and Fahrenheit passed");
}
