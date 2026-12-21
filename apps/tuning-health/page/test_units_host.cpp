// SPDX-License-Identifier: GPL-3.0-only
// Health in psi and Fahrenheit: shown values converted, backdrops relabelled, bars left on their metric ranges
#include "apps/tuning-health/page/screen.hpp"
#include <assert.h>

const sport_page::Files sport_page::files = SPORT_PAGE_FILES(".", "health.so", "want", "did", "loaded",
    "health.log", "reader.log", "HEALTH");

using namespace sport_page;

static void targets() {
    Models m;
    m.unit = units::metric_units();
    HealthComparison row = HealthComparison();
    row.target_status = HEALTH_FRESH;
    for (int step = -1; step <= 37; ++step) {
        row.target = step*5;
        m.comparison(0, row, 0, 180);
        assert(m.at(51) == unsigned(55055 + (step < 0 ? 0 : step > 36 ? 36 : step)));
        assert(m.at(55) == 55110 && m.at(69) == 55210 && m.at(70) == 55263);
    }
    row.target_status = HEALTH_STALE;
    m.comparison(0, row, 0, 180);
    assert(m.at(51) == 55054 && m.at(64) == 55263);
    row.actual_status = row.target_status = HEALTH_FRESH;
    row.actual = row.target = 100;
    m.unit.psi = true;
    m.comparison(0, row, 0, 200);
    assert(m.at(51) == 55073 && m.at(54) == 55138 && m.at(55) == 55134 && m.at(64) == 55290);
}

int main() {
    targets();
    HealthState state = HealthState();
    state.values[HEALTH_OIL].valid = 1;
    state.values[HEALTH_OIL].units = 100;
    Models metric, imperial;
    metric.select(state, units::metric_units());
    const units::Choice all = {true, true, true, true, units::mpg_us};
    imperial.select(state, all);
    assert(metric.at(31) == 55000 && metric.at(32) == 55004);
    assert(imperial.at(31) == 55003 && imperial.at(32) == 55005);
    // 100 C oil is 212 F on the same bar level
    assert(imperial.at(79) == 55642 && imperial.at(80) == 55641 && imperial.at(81) == 55642);
    assert(imperial.at(82) == metric.at(82));
    // 1.00 bar of boost is 14.5 psi, shown as hundredths; rail pressure stays in bar
    assert(imperial.shown(0, 100) == 1450 && imperial.shown(0, -20) == -290 && imperial.shown(1, 100) == 100);
    units::Choice psi = units::metric_units();
    psi.psi = true;
    imperial.select(state, psi);
    assert(imperial.at(31) == 55001 && imperial.at(79) == metric.at(79));
    puts("Health in psi and Fahrenheit passed");
}
