// SPDX-License-Identifier: GPL-3.0-only
// select Health digits, comparison tracks and target markers
#ifndef APPS_TUNING_HEALTH_BASIC_HPP
#define APPS_TUNING_HEALTH_BASIC_HPP
#include "apps/tuning-health/health/health.h"
#include "platform/sport-page/convert.hpp"
#include "platform/sport-page/images.hpp"
#include "platform/sport-page/units.hpp"

namespace sport_page {
// boost in psi and temperatures in Fahrenheit are shown values only: bars, markers and warnings stay metric;
// rail pressure stays in bar, as psi would need a fifth digit
struct Models : ImageSet<31, 90> {
    units::Choice unit;

    struct Scale {
        HealthChannel channel;
        int low, working, limit;

        unsigned fill(int v) const {
            return v <= working ? level(v-low, working-low, 16) : 16 + level(v-working, limit-working, 16);
        }
    };

    void digits(unsigned model, unsigned base, unsigned cells, int value, HealthStatus status, bool decimal,
                bool sign = false) {
        for (unsigned i = 0; i < cells; ++i) at(model+i) = base+11;
        if (status == HEALTH_REFUSED) {
            for (unsigned i = 0; i < 3; ++i) at(model+i) = base+15-i;
        } else if (status != HEALTH_FRESH) {
            at(model) = base+10;
        } else {
            unsigned n = value < 0 ? -value : value;
            unsigned i = 0;
            if (decimal && n >= 1000) {
                n = (n+50) / 100;  // from 10 up there is room for whole numbers only
                decimal = false;
            }
            if (!decimal && n > 999) {
                at(model) = base+10;
                return;
            }
            do {
                at(model+i) = base + (decimal && i == 2 ? 16 : 0) + n%10;
                n /= 10;
                ++i;
            } while (n || (decimal && i < 3));
            if (sign || value < 0) at(model+i) = base + (value < 0 ? 10 : 12);
        }
    }

    // whole bar up to 3000: the leading image holds the hundreds, one or two digits, since Classic draws no more
    // images on this page
    void rail(unsigned model, unsigned base, unsigned lead, int value, HealthStatus status) {
        const unsigned n = value < 0 ? 0 : value, blank = 31, n_of_na = 32;
        const bool valid = status == HEALTH_FRESH && n/100 < blank;
        at(model) = base + (valid ? n%10 : status == HEALTH_REFUSED ? 15 : 10);
        at(model+1) = base + (valid && n >= 10 ? n/10%10 : status == HEALTH_REFUSED ? 14 : 11);
        at(model+2) = lead + (valid && n >= 100 ? n/100 : status == HEALTH_REFUSED ? n_of_na : blank);
    }

    // hundredths of a bar in hundredths of a psi
    int shown(unsigned index, int value) const {
        return index == 0 && unit.psi ? units::scaled(value, 145038, 10000) : value;
    }

    void hide(unsigned first, unsigned count) {
        for (unsigned i = 0; i < count; ++i) at(first+i) = 55027+11;
    }

    int row(unsigned index, unsigned model, unsigned cells, HealthComparison r, HealthSpan scale) {
        const bool decimal = index != 1;
        const bool bad = r.outside_tolerance;
        const bool refused = r.actual_status == HEALTH_REFUSED || r.target_status == HEALTH_REFUSED;
        const HealthStatus diff = r.paired ? HEALTH_FRESH : refused ? HEALTH_REFUSED : HEALTH_STALE;
        if (index == 1) {
            rail(model, 55001, 55620, r.actual, r.actual_status);
            rail(model+cells, 55027, 55653, r.target, r.target_status);
        } else {
            digits(model, 55001, cells, shown(index, r.actual), r.actual_status, decimal);
            digits(model+cells, 55027, cells, shown(index, r.target), r.target_status, decimal);
        }
        model += 2*cells;
        digits(model, bad ? 55053 : 55027, 4, shown(index, r.difference), diff, decimal, true);
        if (r.no_target) hide(model-cells, cells+4);
        const unsigned lit = r.actual_status == HEALTH_FRESH ? level(r.actual-scale.low, scale.span, 30) : 0;
        at(model+4) = (bad ? 55136 : 55105) + lit;
        at(84+index) = (bad ? 55405 : 55374) + lit;
        const unsigned marker = r.target_status == HEALTH_FRESH ? 1 + level(r.target-scale.low, scale.span, 100) : 0;
        at(model+5) = 55167 + marker;
        at(87+index) = 55436 + marker;
        if (!r.paired || r.actual_status != HEALTH_FRESH || r.target_status != HEALTH_FRESH) return 0;
        // a target at the top of its range is only a floor: boost under it misses, anything else is unknown
        if (r.saturated) return bad && r.difference < 0 ? 2 : 0;
        return bad ? 2 : 1;
    }

    void temperature(const HealthState& state, unsigned model, const Scale& scale) {
        const HealthStatus status = health_status(&state, scale.channel);
        const int v = health_temperature(&state, scale.channel);
        digits(model, 55079, 3, unit.fahrenheit ? units::fahrenheit(v) : v, status, false);
        const unsigned base = v >= scale.limit ? 55335 : v >= scale.working ? 55302 : 55269;
        at(model+3) = status == HEALTH_FRESH ? base + scale.fill(v) : 55269;
    }

    void select(const HealthState& state, const units::Choice& shown_units) {
        unit = shown_units;
        const unsigned look = unit.psi + 2 * unit.fahrenheit;
        at(31) = state.diesel ? 55604 + look : look ? 55599 + look : 55000;
        at(90) = state.diesel ? 55608 + unit.psi : unit.psi ? 55603 : 55373;
        const HealthComparison boost = health_compare(&state, HEALTH_BOOST);
        const int b = row(0, 32, 4, boost, health_span(&state, HEALTH_BOOST));
        const int r = row(1, 46, 3, health_compare(&state, HEALTH_RAIL), health_span(&state, HEALTH_RAIL));
        const int l = row(2, 58, 3, health_compare(&state, HEALTH_LAMBDA), health_span(&state, HEALTH_LAMBDA));
        static const Scale scales[] = {
#define SCALE(channel, label, low, working, limit) {channel, low, working, limit},
#include "apps/tuning-health/scales.inc"
#undef SCALE
        };
        for (unsigned i = 0; i < 3; ++i) temperature(state, 70+4*i, scales[i]);
        at(82) = state.diesel || !b || !r || !l ? 55368 : b+r+l == 3 ? 55369 : 55370;
        at(83) = boost.saturated && boost.target_status == HEALTH_FRESH ? 55372 : 55371;
    }
};
}
#endif
