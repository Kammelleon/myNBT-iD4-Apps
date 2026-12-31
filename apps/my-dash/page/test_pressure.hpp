// SPDX-License-Identifier: GPL-3.0-only
// the oil pressure, its bar and its target
#ifndef APPS_MY_DASH_PAGE_TEST_PRESSURE_HPP
#define APPS_MY_DASH_PAGE_TEST_PRESSURE_HPP
#include "apps/my-dash/page/test_scene.hpp"

// oil pressure is measured with the air pressure in it
static void oilPressure() {
    sport_page::Dash page;
    useN55(page);
    page.didReply(pressure, 1016, 1000);
    show(page, idleData(), 1100);
    assert(at(M_PRESSURE) == PRESSURE_TENTHS + 100);
    page.didReply(ambient, idle_raw[ambient], 1000);
    show(page, idleData(), 1100);
    assert(at(M_PRESSURE) == PRESSURE_TENTHS && at(M_PRESSURE_BAR) == SLIM_BAR);
    page.didReply(pressure, 9000, 1000);
    show(page, idleData(), 1100);
    assert((at(M_PRESSURE) - PRESSURE_TENTHS) / 10 == 8 && at(M_PRESSURE_BAR) == SLIM_BAR + 24);
    // the target: a dash until it answers, its number with the mark, in psi as well, and never past the bar
    assert(at(M_PRESSURE_MARK) == PRESSURE_TARGETS + PRESSURE_FULL + 1);
    page.didReply(pressure_target, idle_raw[pressure_target], 1000);
    show(page, idleData(), 1100);
    const unsigned aim = at(M_PRESSURE_MARK) - PRESSURE_TARGETS;
    assert(aim >= 14 && aim <= 16);
    units::Choice imperial = units::Choice();
    imperial.psi = true;
    page.units(imperial);
    show(page, idleData(), 1100);
    assert(at(M_PRESSURE_MARK) == PRESSURE_TARGETS_PSI + aim);
    page.didReply(pressure_target, 9000, 1200);
    show(page, idleData(), 1300);
    assert(at(M_PRESSURE_MARK) == PRESSURE_TARGETS_PSI + PRESSURE_FULL);
}
#endif
