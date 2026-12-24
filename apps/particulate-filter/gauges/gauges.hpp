// SPDX-License-Identifier: GPL-3.0-only
// M Gauges: a dial of the exhaust temperature around the filter's face
#ifndef APPS_PARTICULATE_FILTER_GAUGES_GAUGES_HPP
#define APPS_PARTICULATE_FILTER_GAUGES_GAUGES_HPP
#include "apps/particulate-filter/filter/filter.hpp"

namespace sport_page {
struct Models : particulate::ColumnSet<251, 231> {
    enum { white = 55032, dials = 55170, soot = 55250, drop = 55266, exhaust = 55282, fire = 55298, faces = 55320 };
    enum { dial_c = 800, face_levels = 20 };

    void select(const particulate::View& v, const units::Choice& u) {
        frame(v, u.fahrenheit, u.miles);
        const unsigned blades = v.exhaust_c.valid ? level(v.exhaust_c.number, dial_c, dial::count) : 0;
        for (unsigned i = 0; i < dial::sectors; ++i) at(209 + i) = dial::image(dials, i, blades);
        const unsigned lit = particulate::cutaway::lit(v.soot_dg, face_levels);
        at(217) = faces + lit + (lit && v.burning() ? unsigned(face_levels) : 0u);
        number(218, v.burning() ? fire : exhaust, 4, particulate::View::shown_c(v.exhaust_c, u.fahrenheit));
        tenths(222, soot, v.soot_dg);
        number(227, drop, 4, v.drop_mbar);
        column(v, white, u.miles);
    }
};
}
#endif
