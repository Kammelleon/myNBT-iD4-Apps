// SPDX-License-Identifier: GPL-3.0-only
// M Bars: the filter in section, whose channels light up with the soot
#ifndef APPS_PARTICULATE_FILTER_BARS_BARS_HPP
#define APPS_PARTICULATE_FILTER_BARS_BARS_HPP
#include "apps/particulate-filter/filter/filter.hpp"

namespace sport_page {
struct Models : particulate::ColumnSet<249, 229> {
    enum { white = 55032, fire = 55048, picture = 55170, cool = 55180, hot = 55216 };

    void select(const particulate::View& v, const units::Choice& u) {
        frame(v, u.fahrenheit, u.miles);
        at(209) = picture;
        for (unsigned i = 0; i < particulate::cutaway::slices; ++i)
            at(210 + i) = particulate::cutaway::image(v.burning() ? hot : cool, i, v.soot_dg);
        number(216, v.burning() ? fire : white, 4, particulate::View::shown_c(v.exhaust_c, u.fahrenheit));
        tenths(220, white, v.soot_dg);
        number(225, white, 4, v.drop_mbar);
        column(v, white, u.miles);
    }
};
}
#endif
