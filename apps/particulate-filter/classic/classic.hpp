// SPDX-License-Identifier: GPL-3.0-only
// Classic: five rows in iDrive's own font, what the regeneration does and the filter's picture
#ifndef APPS_PARTICULATE_FILTER_CLASSIC_CLASSIC_HPP
#define APPS_PARTICULATE_FILTER_CLASSIC_CLASSIC_HPP
#include "apps/particulate-filter/filter/filter.hpp"
#include "platform/sport-page/classic.hpp"

namespace sport_page {
struct Models : ClassicSet<31, 42, 21> {
    enum { picture = 55000, cool = 55001, hot = 55037, rule = 63533 };
    enum Word { names, values = 5, unit_names = 10, orange_exhaust = 15 };
    enum StateWord { white_state = 16, orange_state = 18, grey_state = 20 };
    enum Row { soot, exhaust, drop, since, average, rows };

    void row(Row i, const char* name, const char* unit) {
        word(names + i, name);
        word(unit_names + i, unit);
        at(38 + i) = rule;  // models 38 to 42
    }

    void distance(Row i, const particulate::Value& km, bool miles) {
        whole(values + i, particulate::View::shown_km(km, miles).number, km.valid);
    }

    // in white what has ended, in orange what goes on and in grey what is not there
    void state(const particulate::View& v) {
        static const char* const states[particulate::View::states] =
            {"", "No diesel set", "Waiting", "Not known", "No regeneration", "Regenerating", "Regenerated",
             "Interrupted", "Regen. locked"};
        const bool ended = v.state >= particulate::View::completed;
        const unsigned shown = v.burning() ? orange_state : ended ? white_state : grey_state;
        word(shown, states[v.state]);
        if (!v.timed || shown == grey_state) return;
        const unsigned minutes = v.seconds / 60 > 99 ? 99 : v.seconds / 60;
        snprintf(texts[shown + 1], word_size, "%s%u:%02u", v.whole ? "" : "> ", minutes, v.seconds % 60);
    }

    void select(const particulate::View& v, const units::Choice& u) {
        const char* const way = u.miles ? "mi" : "km";
        at(31) = picture;
        const unsigned lit = cutaway::lit(v.soot_dg.number, v.soot_dg.valid, particulate::View::soot_full_dg);
        for (unsigned i = 0; i < cutaway::slices; ++i)
            at(32 + i) = cutaway::image(v.burning() ? hot : cool, i, lit);
        row(soot, "Soot (calc.)", "g");
        row(exhaust, "Exhaust gas", u.fahrenheit ? "\xB0" "F" : "\xB0" "C");
        row(drop, "Pressure drop", "mbar");
        row(since, "Since last", way);
        row(average, "Average", way);
        fraction(values + soot, v.soot_dg.number, v.soot_dg.valid, 1);
        const particulate::Value heat = particulate::View::shown_c(v.exhaust_c, u.fahrenheit);
        whole(v.burning() ? unsigned(orange_exhaust) : unsigned(values + exhaust), heat.number, heat.valid);
        whole(values + drop, v.drop_mbar.number, v.drop_mbar.valid);
        distance(since, v.since_km, u.miles);
        distance(average, v.average_km, u.miles);
        state(v);
    }
};
}
#endif
