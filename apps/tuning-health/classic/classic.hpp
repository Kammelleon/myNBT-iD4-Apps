// SPDX-License-Identifier: GPL-3.0-only
// Health comparisons on silver bars and the three temperature readings
#ifndef APPS_TUNING_HEALTH_CLASSIC_HPP
#define APPS_TUNING_HEALTH_CLASSIC_HPP
#include "apps/tuning-health/readings.hpp"
#include "platform/sport-page/classic.hpp"

namespace sport_page {
struct Models : Readings<45, ClassicSet<31, 45, 28> > {
    enum Word { names, actual = 3, pressure = 6, targets = 8, warnings = 11, heading = 14, ceiling,
                sensors, temperatures = 19, degrees_unit = 22, hot = 25 };

    void value(unsigned index, unsigned row, int measured, bool valid) {
        const int display = shown(row, measured);
        const Reading reading(display, row != 1);
        if (reading.decimal) fraction(index, display, valid, 2);
        else whole(index, reading.negative ? -int(reading.n) : int(reading.n), valid && reading.n <= 9999);
    }

    void comparison(unsigned i, HealthComparison r, HealthSpan scale) {
        const bool valid = r.actual_status == HEALTH_FRESH, target = r.target_status == HEALTH_FRESH;
        const bool warning = valid && r.outside_tolerance;
        word((warning ? actual : warnings) + i, "");
        value((warning ? warnings : actual) + i, i, r.actual, valid);
        value(targets + i, i, r.target, target);
        if (r.no_target) word(targets + i, "");
        slider(31 + 2*i, 55000, r.actual, valid, r.target, target, scale.low, scale.span);
    }

    void select(const HealthState& state, const units::Choice& choice) {
        unit = choice;
        word(names, "Boost");
        word(names + 1, "Rail");
        word(names + 2, "Lambda");
        word(pressure, choice.psi ? "psi" : "bar");
        word(pressure + 1, "bar");
        word(heading, "Target");
        const HealthComparison boost = health_compare(&state, HEALTH_BOOST);
        word(ceiling, boost.saturated && boost.target_status == HEALTH_FRESH ? "MAX" : "");
        comparison(0, boost, health_span(&state, HEALTH_BOOST));
        comparison(1, health_compare(&state, HEALTH_RAIL), health_span(&state, HEALTH_RAIL));
        comparison(2, health_compare(&state, HEALTH_LAMBDA), health_span(&state, HEALTH_LAMBDA));
        for (unsigned i = 37; i <= 45; ++i) at(i) = 63533;
        static const char* const labels[] = {"Charge air", "Engine oil", "Coolant"};
        for (unsigned i = 0; i < 3; ++i) {
            const Scale& sensor = scale(i);
            word(sensors + i, labels[i]);
            const bool valid = health_status(&state, sensor.channel) == HEALTH_FRESH;
            degrees(temperatures + i, hot + i, degrees_unit + i, health_temperature(&state, sensor.channel),
                    valid, sensor.limit, choice.fahrenheit);
        }
    }
};
}
#endif
