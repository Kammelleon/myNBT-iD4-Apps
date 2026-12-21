// SPDX-License-Identifier: GPL-3.0-only
// comparison bars with independent target markers, signed differences and thermal warnings
#ifndef APPS_TUNING_HEALTH_BARS_HPP
#define APPS_TUNING_HEALTH_BARS_HPP
#include "apps/tuning-health/readings.hpp"

namespace sport_page {
struct Models : Readings<80> {
    void digits(unsigned model, unsigned base, unsigned cells, int value, HealthStatus status, bool decimal,
                bool sign = false) {
        for (unsigned i = 0; i < cells; ++i) at(model+i) = base+11;
        if (status == HEALTH_REFUSED) {
            for (unsigned i = 0; i < 3; ++i) at(model+i) = base+15-i;
        } else if (status != HEALTH_FRESH) {
            at(model) = base+10;
        } else {
            const Reading r(value, decimal);
            unsigned n = r.n;
            unsigned i = 0;
            decimal = r.decimal;
            do {
                at(model+i) = base + (decimal && i == 2 ? 16 : 0) + n%10;
                n /= 10;
                ++i;
            } while (n || (decimal && i < 3));
            if (sign || value < 0) at(model+i) = base + (value < 0 ? 10 : 12);
        }
    }

    void row(unsigned index, unsigned model, unsigned cells, HealthComparison r, int low, int span) {
        const bool decimal = index != 1;
        const bool refused = r.actual_status == HEALTH_REFUSED || r.target_status == HEALTH_REFUSED;
        const HealthStatus diff = r.paired ? HEALTH_FRESH : refused ? HEALTH_REFUSED : HEALTH_STALE;
        digits(model, 55010, cells, shown(index, r.actual), r.actual_status, decimal);
        digits(model+cells, 55036, cells, shown(index, r.target), r.target_status, decimal);
        model += 2*cells;
        digits(model, r.outside_tolerance ? 55062 : 55036, 4, shown(index, r.difference), diff, decimal, true);
        at(model+4) = 55170 + (r.actual_status == HEALTH_FRESH ? level(r.actual-low, span, 36) : 0);
        at(model+5) = 55210 + (r.target_status == HEALTH_FRESH ? 1 + level(r.target-low, span, 100) : 0);
    }

    void temperature(const HealthState& state, unsigned model, HealthChannel channel, int working, int limit) {
        const HealthStatus status = health_status(&state, channel);
        const int c = health_temperature(&state, channel);
        const unsigned glyphs = status != HEALTH_FRESH ? 55088 : c >= limit ? 55140 : c < working ? 55114 : 55088;
        digits(model, glyphs, 3, unit.fahrenheit ? units::fahrenheit(c) : c, status, false);
    }

    void select(const HealthState& state, const units::Choice& choice) {
        unit = choice;
        at(31) = 55000 + unit.psi + 2*unit.fahrenheit;
        at(32) = 55004 + unit.psi;
        const HealthComparison boost = health_compare(&state, HEALTH_BOOST);
        row(0, 33, 4, boost, 0, 200);
        row(1, 47, 3, health_compare(&state, HEALTH_RAIL), 0, 200);
        row(2, 59, 3, health_compare(&state, HEALTH_LAMBDA), 60, 80);
        for (unsigned i = 0; i < 3; ++i) {
            const Scale& t = scale(i);
            temperature(state, 71+3*i, t.channel, t.working, t.limit);
        }
        at(80) = 55312 + (boost.saturated && boost.target_status == HEALTH_FRESH);
    }
};
}
#endif
