// SPDX-License-Identifier: GPL-3.0-only
// M Bars: the battery with an open front, whose cells light up with the charge
#ifndef APPS_BATTERY_BARS_BARS_HPP
#define APPS_BATTERY_BARS_BARS_HPP
#include "apps/battery/battery/battery.hpp"

namespace sport_page {
struct Models : battery::ColumnSet<240, 223> {
    enum { amperes = 55010, small = 55016, white = 55032, charge = 55048, fire = 55180 };
    enum { picture = 55170, cool = 55200, hot = 55236, gone = 55400 };

    void select(const battery::View& v, const units::Choice& u) {
        frame(v, u.fahrenheit);
        // the current stands behind its word, and only behind one that speaks of it
        const bool told = v.state >= battery::View::charging;
        for (unsigned i = 0; i < 6; ++i) at(203 + i) = small + (i == 1 ? narrow : blank);
        if (told) tenths(203, small, 4, v.amps);
        at(209) = amperes + told;
        at(210) = picture;
        const unsigned lit = cutaway::lit(v.percent.number, v.percent.valid, 100);
        for (unsigned i = 0; i < cutaway::slices; ++i) at(211 + i) = cutaway::image(v.low() ? hot : cool, i, lit);
        number(217, v.old ? gone : v.low() ? fire : charge, 3, v.percent);
        number(220, white, 3, v.heat(u.fahrenheit));
        column(v, white);
    }
};
}
#endif
