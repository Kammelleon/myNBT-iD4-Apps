// SPDX-License-Identifier: GPL-3.0-only
// Basic: the charge as one long bar and every reading in plain figures
#ifndef APPS_BATTERY_BASIC_BASIC_HPP
#define APPS_BATTERY_BASIC_BASIC_HPP
#include "apps/battery/battery/battery.hpp"

namespace sport_page {
struct Models : battery::BatterySet<233> {
    enum { charge = 55032, fire = 55048, reading = 55064, ways = 55100, smalls = 55190, drains = 55230, gone = 55400 };
    enum { way_levels = 40, small_levels = 32, alternator_amps = 200 };

    unsigned volts_bar(const battery::Value& v) {
        using battery::View;
        return smalls + (v.valid ? level(v.number - View::volts_from, View::volts_span, small_levels) : 0);
    }

    void select(const battery::View& v, const units::Choice& u) {
        frame(v, u.fahrenheit);
        number(203, v.old ? gone : v.low() ? fire : charge, 3, v.percent);
        at(206) = ways + v.low() * (way_levels + 1) + (v.percent.valid ? level(v.percent.number, 100, way_levels) : 0);
        tenths(207, reading, 4, v.amps);
        number(213, reading, 3, v.heat(u.fahrenheit));
        drain(216, reading, drains, v);
        tenths(220, reading, 2, v.volts);
        at(224) = volts_bar(v.volts);
        tenths(225, reading, 2, v.wanted);
        at(229) = volts_bar(v.wanted);
        number(230, reading, 3, v.alternator);
        at(233) = smalls + (v.alternator.valid ? level(v.alternator.number, alternator_amps, small_levels) : 0);
    }
};
}
#endif
