// SPDX-License-Identifier: GPL-3.0-only
// Basic: how often the filter regenerates, from the engine's own mileage at the last five times
#ifndef APPS_PARTICULATE_FILTER_BASIC_BASIC_HPP
#define APPS_PARTICULATE_FILTER_BASIC_BASIC_HPP
#include "apps/particulate-filter/filter/filter.hpp"

namespace sport_page {
struct Models : particulate::FilterSet<256> {
    enum { since = 55032, reading = 55048, fire = 55064, pale = 55080 };
    enum { ways = 55100, marks = 55190, columns = 55240, smalls = 55280 };
    enum { way_levels = 40, column_levels = 12, small_levels = 32 };
    enum { way_km = 1000, column_km = 600, soot_dg = 400, exhaust_c = 800, drop_mbar = 200 };

    // the level of a bar in one of its colours, each with an empty bar before it
    static unsigned lit(const particulate::Value& v, unsigned full, unsigned levels, unsigned colour = 0) {
        return colour * (levels + 1) + (v.valid ? level(v.number, full, levels) : 0);
    }

    void select(const particulate::View& v, const units::Choice& u) {
        using particulate::View;
        const bool burning = v.burning();
        frame(v, u.miles, u.fahrenheit);
        number(209, since, 5, View::shown_km(v.since_km, u.miles));
        at(214) = ways + lit(v.since_km, way_km, way_levels, burning);
        at(215) = marks + (v.average_km.valid ? 1 + level(v.average_km.number, way_km, way_levels) : 0);
        number(216, pale, 4, View::shown_km(v.average_km, u.miles));
        for (unsigned i = 0; i < View::gaps; ++i) {
            at(220 + 5*i) = columns + lit(v.gap_km[i], column_km, column_levels);
            number(221 + 5*i, pale, 4, View::shown_km(v.gap_km[i], u.miles));
        }
        at(240) = columns + lit(v.since_km, column_km, column_levels, burning ? 2 : 1);
        tenths(241, reading, v.soot_dg);
        at(246) = smalls + lit(v.soot_dg, soot_dg, small_levels);
        number(247, burning ? fire : reading, 4, View::shown_c(v.exhaust_c, u.fahrenheit));
        at(251) = smalls + lit(v.exhaust_c, exhaust_c, small_levels, burning);
        number(252, reading, 4, v.drop_mbar);
        at(256) = smalls + lit(v.drop_mbar, drop_mbar, small_levels);
    }
};
}
#endif
