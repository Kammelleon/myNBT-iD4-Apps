// SPDX-License-Identifier: GPL-3.0-only
// every reading in iDrive's own font, with the comparisons on silver bars as well
#ifndef APPS_MODO_SOVIETICO_CLASSIC_CLASSIC_HPP
#define APPS_MODO_SOVIETICO_CLASSIC_CLASSIC_HPP
#include "apps/modo-sovietico/readings.hpp"
#include "platform/sport-page/classic.hpp"

namespace sport_page {
// layout.py places the words in this order; the page takes 40 at most
struct Models : ClassicSet<31, 45, 40> {
    enum { sliders = 31, rules = 37, line = 63533 };
    enum Word { names, actual = names + 3, bar_units = actual + 3, targets = bar_units + 2, warnings = targets + 3,
                heading = warnings + 3, sensors, temperatures = sensors + 3, degree_units = temperatures + 3,
                hot = degree_units + 3, oil_names = hot + 3, oil_values = oil_names + 3, oil_unit = oil_values + 3,
                performance, performance_units = performance + 3 };

    // hundredths below ten and whole numbers from there on; rail pressure is whole
    void compared_value(unsigned index, unsigned row, int value, bool valid, const units::Choice& unit) {
        const int number = shown(row, value, unit), size = number < 0 ? -number : number;
        if (row != 1 && size < 1000) return fraction(index, number, valid, 2);
        const int half = number < 0 ? -50 : 50;
        whole(index, row == 1 ? number : (number + half) / 100, valid);
    }

    // a reading out of tolerance stands in the orange word that lies in the same place
    void comparison(unsigned row, const HealthComparison& r, const units::Choice& unit) {
        const bool valid = r.actual_status == HEALTH_FRESH, target = r.target_status == HEALTH_FRESH;
        const bool warning = valid && r.outside_tolerance;
        const HealthSpan scale = health_span(compared(row));
        word((warning ? actual : warnings) + row, "");
        compared_value((warning ? warnings : actual) + row, row, r.actual, valid, unit);
        compared_value(targets + row, row, r.target, target, unit);
        slider(sliders + 2 * row, 55000, r.actual, valid, r.target, target, scale.low, scale.span);
    }

    void comparisons(const HealthState& state, const units::Choice& unit) {
        static const char* const labels[] = {"Boost", "Rail", "Lambda"};
        for (unsigned i = 0; i < 3; ++i) {
            word(names + i, labels[i]);
            comparison(i, health_compare(&state, compared(i)), unit);
        }
        word(bar_units, unit.psi ? "psi" : "bar");
        word(bar_units + 1, "bar");
        // over the target of the boost, which is at the top of the engine's range
        const HealthComparison boost = health_compare(&state, HEALTH_BOOST);
        word(heading, boost.saturated && boost.target_status == HEALTH_FRESH ? "MAX" : "Target");
    }

    void heat(const HealthState& state, bool fahrenheit) {
        static const char* const labels[] = {"Charge air", "Oil", "Coolant"};
        for (unsigned i = 0; i < 3; ++i) {
            const TemperatureScale& sensor = temperature_scale(i);
            word(sensors + i, labels[i]);
            degrees(temperatures + i, hot + i, degree_units + i, health_temperature(&state, sensor.channel),
                    health_status(&state, sensor.channel) == HEALTH_FRESH, sensor.limit, fahrenheit);
        }
    }

    void oil_pressure(const oil::View& v, bool psi) {
        static const char* const labels[] = {"Oil pressure", "Lowest", "Highest"};
        const oil::Value values[] = {v.now, v.lowest, v.highest};
        for (unsigned i = 0; i < 3; ++i) {
            word(oil_names + i, labels[i]);
            if (psi) whole(oil_values + i, oil::Scale::psi(values[i].number), values[i].valid);
            else fraction(oil_values + i, (values[i].number + 5) / 10, values[i].valid, 1);
        }
        word(oil_unit, psi ? "psi" : "bar");
    }

    void select(const Readings& r, const units::Choice& unit) {
        const SportData& d = r.engine;
        for (unsigned i = rules; i < unsigned(start + count); ++i) at(i) = line;
        comparisons(r.health, unit);
        heat(r.health, unit.fahrenheit);
        oil_pressure(r.pressure, unit.psi);
        whole(performance, d.rpm, d.valid & SPORT_RPM);
        whole(performance + 1, unit.miles ? units::mph(d.kmh) : d.kmh, d.valid & SPORT_KMH);
        whole(performance + 2, unit.pound_feet ? units::pound_feet(d.nm) : d.nm, d.valid & SPORT_NM);
        word(performance_units, "rpm");
        word(performance_units + 1, unit.miles ? "mph" : "km/h");
        word(performance_units + 2, unit.pound_feet ? "lb-ft" : "Nm");
    }
};
}
#endif
