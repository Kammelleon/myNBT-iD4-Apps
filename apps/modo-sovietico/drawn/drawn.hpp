// SPDX-License-Identifier: GPL-3.0-only
// the image models of Basic, M Gauges and M Bars, which differ only in their artwork; art/drawn_panel.py places them
#ifndef APPS_MODO_SOVIETICO_DRAWN_DRAWN_HPP
#define APPS_MODO_SOVIETICO_DRAWN_DRAWN_HPP
#include "apps/modo-sovietico/drawn/compact.hpp"
#include "apps/modo-sovietico/readings.hpp"
#include "platform/sport-page/dial.hpp"

namespace sport_page {
// levels: the first image of the oil pressure's dial or bar, by which an installed style is recognized
// nm_bars: that of the torque's bar
template<unsigned levels, unsigned nm_bars>
struct DrawnSet : CompactSet<31, 90> {
    enum { panels = 55000, columns = 55002, strips = 55004, now = 55080, extremes = 55130 };
    enum { large = 55200, small = 55450, small_red = 55670 };
    enum { bars = 55900, marks = 55980, heat = 56090, rpm_bars = 56130 };
    enum { verdicts = 56210, ceilings = 56213 };
    // every bar but that of the oil pressure is one image, whose lit part has this many steps
    enum { steps = 36, mark_steps = 100, overheated = steps + 1, most_hundreds = 90 };
    enum Verdict { no_verdict, on_target, out_of_tolerance };

    void pressures(const oil::View& v, bool psi) {
        const unsigned lit = oil::Scale(psi).level(v.now, dial::count);
        for (unsigned i = 0; i < dial::sectors; ++i) at(34 + i) = dial::image(levels, i, lit);
        const oil::Value values[] = {v.now, v.lowest, v.highest};
        for (unsigned i = 0; i < 3; ++i) {
            const int shown = psi ? oil::Scale::psi(values[i].number) : (values[i].number + 5) / 10;
            pressure(42 + 2 * i, i ? extremes : now, shown, values[i].valid, psi);
        }
    }

    void compare(unsigned model, unsigned base, unsigned row, int value, HealthStatus status, bool sign = false) {
        if (status != HEALTH_FRESH) missing(model, base, status == HEALTH_REFUSED);
        else if (row == 1) whole(model, base, value, true, leads - 1, sign);
        else hundredths(model, base, value, sign);
    }

    Verdict comparison(unsigned row, const HealthComparison& r, const units::Choice& unit) {
        const unsigned model = 48 + 8 * row;
        const HealthSpan scale = health_span(compared(row));
        const bool actual = r.actual_status == HEALTH_FRESH, target = r.target_status == HEALTH_FRESH;
        const bool refused = r.actual_status == HEALTH_REFUSED || r.target_status == HEALTH_REFUSED;
        const bool bad = r.outside_tolerance;
        compare(model, large, row, shown(row, r.actual, unit), r.actual_status);
        compare(model + 2, small, row, shown(row, r.target, unit), r.target_status);
        compare(model + 4, bad ? small_red : small, row, shown(row, r.difference, unit),
                r.paired ? HEALTH_FRESH : refused ? HEALTH_REFUSED : HEALTH_STALE, true);
        at(model + 6) = bars + (actual ? level(r.actual - scale.low, scale.span, steps) : 0);
        at(model + 7) = marks + (target ? 1 + level(r.target - scale.low, scale.span, mark_steps) : 0);
        if (!r.paired || !actual || !target) return no_verdict;
        // a target at the top of its range is only a floor: boost under it misses, anything else is unknown
        if (r.saturated) return bad && r.difference < 0 ? out_of_tolerance : no_verdict;
        return bad ? out_of_tolerance : on_target;
    }

    void comparisons(const HealthState& state, const units::Choice& unit) {
        bool complete = true, good = true;
        for (unsigned row = 0; row < 3; ++row) {
            const Verdict verdict = comparison(row, health_compare(&state, compared(row)), unit);
            complete = complete && verdict != no_verdict;
            good = good && verdict == on_target;
        }
        at(89) = verdicts + (!complete ? no_verdict : good ? on_target : out_of_tolerance);
        const HealthComparison boost = health_compare(&state, HEALTH_BOOST);
        at(90) = ceilings + (boost.saturated && boost.target_status == HEALTH_FRESH);
    }

    // the working temperature stands in the middle of its bar
    static unsigned warmth(const TemperatureScale& scale, int celsius) {
        if (celsius >= scale.limit) return overheated;
        if (celsius <= scale.working) return level(celsius - scale.low, scale.working - scale.low, steps / 2);
        return steps / 2 + level(celsius - scale.working, scale.limit - scale.working, steps / 2);
    }

    void temperatures(const HealthState& state, bool fahrenheit) {
        for (unsigned i = 0; i < 3; ++i) {
            const TemperatureScale& scale = temperature_scale(i);
            const HealthStatus status = health_status(&state, scale.channel);
            const int celsius = health_temperature(&state, scale.channel);
            const unsigned model = 72 + 3 * i;
            if (status == HEALTH_FRESH)
                whole(model, large, fahrenheit ? units::fahrenheit(celsius) : celsius, true, most_hundreds);
            else missing(model, large, status == HEALTH_REFUSED);
            at(model + 2) = heat + (status == HEALTH_FRESH ? warmth(scale, celsius) : 0);
        }
    }

    void performance(const SportData& d, const units::Choice& unit) {
        const bool rpm = d.valid & SPORT_RPM, nm = d.valid & SPORT_NM;
        whole(81, large, d.rpm, rpm, most_hundreds);
        at(83) = rpm_bars + (rpm ? level(d.rpm, rpm_end, steps) : 0);
        whole(84, large, unit.miles ? units::mph(d.kmh) : d.kmh, d.valid & SPORT_KMH, most_hundreds);
        whole(86, large, unit.pound_feet ? units::pound_feet(d.nm) : d.nm, nm, most_hundreds);
        at(88) = nm_bars + (nm ? level(d.nm, nm_end, steps) : 0);
    }

    void select(const Readings& r, const units::Choice& unit) {
        at(31) = panels + unit.psi;
        at(32) = columns + unit.fahrenheit;
        at(33) = strips + unit.miles + 2 * unit.pound_feet;
        pressures(r.pressure, unit.psi);
        comparisons(r.health, unit);
        temperatures(r.health, unit.fahrenheit);
        performance(r.engine, unit);
    }
};
}
#endif
