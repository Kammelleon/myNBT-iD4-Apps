// SPDX-License-Identifier: GPL-3.0-only
// Classic: five rows in iDrive's own font and the battery's picture
#ifndef APPS_BATTERY_CLASSIC_CLASSIC_HPP
#define APPS_BATTERY_CLASSIC_CLASSIC_HPP
#include "apps/battery/battery/battery.hpp"
#include "platform/sport-page/classic.hpp"

namespace sport_page {
struct Models : ClassicSet<31, 42, 16> {
    enum { picture = 55000, cool = 55001, hot = 55037, rule = 63533 };
    enum Row { charge, voltage, current, alternator, heat, rows };
    enum Word { names, values = 5, unit_names = 10, orange_charge = 15 };

    void row(Row i, const char* name, const battery::Value& v, bool tenths, const char* unit) {
        word(names + i, name);
        tenths ? fraction(values + i, v.number, v.valid, 1) : whole(values + i, v.number, v.valid);
        word(unit_names + i, unit);
        at(38 + i) = rule;
    }

    void select(const battery::View& v, const units::Choice& u) {
        static const char* const states[battery::View::states] =
            {"Current", "No engine set", "Current", "Charging", "Supplying", "Current"};
        at(31) = picture;
        const unsigned lit = cutaway::lit(v.percent.number, v.percent.valid, 100);
        for (unsigned i = 0; i < cutaway::slices; ++i) at(32 + i) = cutaway::image(v.low() ? hot : cool, i, lit);
        row(charge, "Charge", v.percent, false, "%");
        // the last known charge, marked without a word
        if (v.old) snprintf(texts[values + charge], word_size, "~%d", v.percent.number);
        row(voltage, "Voltage", v.volts, true, "V");
        row(current, states[v.state], v.amps, true, "A");
        row(alternator, "Alternator", v.alternator, false, "A");
        row(heat, "Temperature", v.heat(u.fahrenheit), false, u.fahrenheit ? "\xB0" "F" : "\xB0" "C");
        if (v.old || !v.low()) return;
        whole(orange_charge, v.percent.number, true);
        word(values + charge, "");
    }
};
}
#endif
