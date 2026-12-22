// SPDX-License-Identifier: GPL-3.0-only
// what the Classic page shows: the state of both gauges and every word on the page
#ifndef APPS_BOOST_SPORT_CLASSIC_CLASSIC_HPP
#define APPS_BOOST_SPORT_CLASSIC_CLASSIC_HPP
#include "platform/sport-page/classic.hpp"
#include "platform/sport-page/convert.hpp"
#include "platform/sport-page/units.hpp"
#include "platform/sport-reader/sport-reader.h"

namespace sport_page {
// a gauge has four numbers after zero, so its end is the next one from the setting on that divides well
struct Scales {
    int rpm, nm, pound_feet;

    bool select(unsigned r, unsigned t) {
        if (r < 6000 || r > 9000 || r % 1000 || t < 500 || t > 1000) return false;
        rpm = r <= 6000 ? 6000 : r <= 8000 ? 8000 : 10000;
        nm = t <= 600 ? 600 : t <= 800 ? 800 : 1000;
        pound_feet = t <= 600 ? 500 : t <= 800 ? 600 : 800;
        return true;
    }
};

struct Models : ClassicSet<31, 50, 27> {
    enum Word { rpm_scale, torque_scale = 5, rpm_value = 10, torque_value, rpm_unit, torque_unit, rpm_name, torque_name,
                names, values = names + 3, row_units = values + 3, hot = row_units + 3 };

    void row(unsigned i, const char* name, int value, bool valid, const char* unit) {
        word(names + i, name);
        whole(values + i, value, valid);
        word(row_units + i, unit);
    }

    void temperature(unsigned i, const char* name, int celsius, bool valid, int red, bool fahrenheit) {
        const int shown = fahrenheit ? units::fahrenheit(celsius) : celsius;
        const bool high = valid && celsius >= red;
        row(i, name, shown, valid, fahrenheit ? "\xB0" "F" : "\xB0" "C");  // iDrive takes Latin-1
        if (high) word(values + i, "");
        high ? whole(hot + i - 1, shown, true) : word(hot + i - 1, "");
    }

    void select(const SportData& d, const Scales& scales, const units::Choice& unit) {
        const bool rpm = d.valid & SPORT_RPM, nm = d.valid & SPORT_NM;
        const int end = unit.pound_feet ? scales.pound_feet : scales.nm;
        const int torque = unit.pound_feet ? units::pound_feet(d.nm) : d.nm;
        at(31) = at(32) = 55000;
        gauge(33, 55001, level(rpm ? d.rpm : 0, scales.rpm, dial::count), rpm);
        gauge(41, 55001, level(nm ? torque : 0, end, dial::count), nm);
        at(49) = at(50) = 63533;
        // thousands with a half between them on the scale to 6000 or 10000
        for (int i = 0; i < 5; ++i) {
            const int tenths = scales.rpm * i / 400;
            tenths % 10 ? fraction(rpm_scale + i, tenths, true, 1) : whole(rpm_scale + i, tenths / 10, true);
            whole(torque_scale + i, end * i / 4, true);
        }
        whole(rpm_value, d.rpm, rpm);
        whole(torque_value, torque, nm);
        word(rpm_unit, "rpm");
        word(torque_unit, unit.pound_feet ? "lb-ft" : "Nm");
        word(rpm_name, "Engine speed");
        word(torque_name, "Torque");
        row(0, "Speed", unit.miles ? units::mph(d.kmh) : d.kmh, d.valid & SPORT_KMH, unit.miles ? "mph" : "km/h");
        temperature(1, "Coolant", d.coolant, d.valid & SPORT_COOLANT, 117, unit.fahrenheit);
        temperature(2, "Oil", d.oil, d.valid & SPORT_OIL, 150, unit.fahrenheit);
    }
};
}
#endif
