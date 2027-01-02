// SPDX-License-Identifier: GPL-3.0-only
// M Gauges: a dial of the charge, the current in large figures and the temperature
#ifndef APPS_BATTERY_GAUGES_GAUGES_HPP
#define APPS_BATTERY_GAUGES_GAUGES_HPP
#include "apps/battery/battery/battery.hpp"

namespace sport_page {
struct Models : battery::ColumnSet<240, 223> {
    enum { white = 55032, dials = 55170, charge = 55250, fire = 55266, amps = 55282, heat = 55298, gone = 55400 };

    void select(const battery::View& v, const units::Choice& u) {
        frame(v, u.fahrenheit);
        tenths(203, amps, 4, v.amps);
        const unsigned blades = v.percent.valid ? level(v.percent.number, 100, dial::count) : 0;
        for (unsigned i = 0; i < dial::sectors; ++i) at(209 + i) = dial::image(dials, i, blades);
        number(217, v.old ? gone : v.low() ? fire : charge, 3, v.percent);
        number(220, heat, 3, v.heat(u.fahrenheit));
        column(v, white);
    }
};
}
#endif
