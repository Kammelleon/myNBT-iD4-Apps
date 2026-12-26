// SPDX-License-Identifier: GPL-3.0-only
// Classic: a bar and a number per cylinder, and a list of battery, charge, speed and coolant, in iDrive's own font
#ifndef APPS_INJECTORS_CLASSIC_CLASSIC_HPP
#define APPS_INJECTORS_CLASSIC_CLASSIC_HPP
#include "apps/injectors/readings/readings.hpp"
#include "platform/sport-page/classic.hpp"

namespace sport_page {
struct Models : ClassicSet<31, 40, 33> {
    // bars: an empty frame, 60 steps below zero to 60 above it in silver, the same in orange and nothing at all
    enum { bars = 55000, bar_steps = 60, bar_limit = 600, orange_bars = bars + 2 * bar_steps + 2,
           no_bar = orange_bars + 2 * bar_steps + 1 };
    enum { rules = 37, rule = 63533, rows = 4 };
    enum Word { white = 0, orange = 6, names = 12, cylinder_word = 18, per_stroke, row_names, values = 24,
                unit_names = 28, state_word = 32 };

    static unsigned bar(const injectors::Value& v, bool beyond) {
        if (!v.valid) return bars;
        const int steps = v.number < 0 ? -int(level(-v.number, bar_limit, bar_steps)) :
                          int(level(v.number, bar_limit, bar_steps));
        return (beyond ? orange_bars : bars + 1) + bar_steps + steps;
    }

    // four cylinders stand in the middle of the six places
    void bar_row(const injectors::View& v) {
        const unsigned fitted = v.fitted ? v.fitted : unsigned(injectors::cylinders);
        const unsigned before = (injectors::cylinders - fitted) / 2;
        for (unsigned place = 0; place < injectors::cylinders; ++place) {
            const unsigned i = place - before;
            if (i >= fitted) {
                at(31 + place) = no_bar;
                continue;
            }
            at(31 + place) = bar(v.correction[i], v.beyond[i]);
            fraction((v.beyond[i] ? orange : white) + place, v.correction[i].number, v.correction[i].valid, 2);
            snprintf(texts[names + place], word_size, "%u", i + 1);
        }
    }

    void row(unsigned i, const char* name, const char* unit) {
        at(rules + i) = rule;
        word(row_names + i, name);
        word(unit_names + i, unit);
    }

    // iDrive takes Latin-1
    void select(const injectors::View& v) {
        static const char* const states[injectors::View::states] =
            {"", "No diesel set", "Waiting", "Engine off", "Not at idle", "Engine cold", "Check injector"};
        bar_row(v);
        word(cylinder_word, "Cylinder");
        word(per_stroke, "mg/stroke");
        row(0, "Battery", "V");
        row(1, "Charge", "%");
        row(2, "Speed", "rpm");
        row(3, "Coolant", "\xB0" "C");
        fraction(values, v.battery.number, v.battery.valid, 2);
        whole(values + 1, v.charge.number, v.charge.valid);
        whole(values + 2, v.rpm.number, v.rpm.valid);
        whole(values + 3, v.coolant.number, v.coolant.valid);
        word(state_word, states[v.state]);
    }
};
}
#endif
