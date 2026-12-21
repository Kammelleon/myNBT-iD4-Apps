// SPDX-License-Identifier: GPL-3.0-only
// select Health numbers, blade sectors and target markers
#ifndef APPS_TUNING_HEALTH_PAGE_MODELS_HPP
#define APPS_TUNING_HEALTH_PAGE_MODELS_HPP
#include "apps/tuning-health/health/health.h"
#include "platform/sport-page/convert.hpp"
#include "platform/sport-page/dial.hpp"
#include "platform/sport-page/images.hpp"
#include "platform/sport-page/units.hpp"

namespace sport_page {
struct Models : ImageSet<31, 87> {
    enum { sectors = 6, blades = sectors * dial::blades };
    units::Choice unit;

    struct Scale {
        HealthChannel channel;
        int low, working, limit;

        unsigned fill(int v) const {
            if (v >= limit) return blades+1;
            if (v <= working) return level(v-low, working-low, blades/2);
            return blades/2 + level(v-working, limit-working, blades/2);
        }
    };

    // boost and lambda switch from hundredths to whole units at ten
    struct Reading {
        unsigned n;
        bool negative, decimal;
        Reading(int value, bool fraction) : n(value < 0 ? -value : value), negative(value < 0),
                                            decimal(fraction && n < 1000) {
            if (fraction && !decimal) n = (n+50)/100;
        }
    };

    void actual(unsigned model, unsigned base, Reading r, HealthStatus status) {
        const unsigned n = r.n;
        at(model) = at(model+2) = base+11;
        at(model+1) = base + (status == HEALTH_REFUSED ? 12 : 10);
        if (status != HEALTH_FRESH || n > 999) return;
        if (r.decimal || n >= 100) {
            at(model+2) = base + (r.decimal ? (r.negative ? 23 : 13) : 0) + n/100;
            const unsigned start = base + (r.negative ? 43 : 0);
            at(model+1) = start + n/10%10;
            at(model) = start + n%10;
        } else if (n >= 10) {
            if (r.negative) at(model+2) = base+10;
            const unsigned start = base + (r.negative ? 0 : 33);
            at(model+1) = start + n/10;
            at(model) = start + n%10;
        } else {
            at(model+1) = base + n;
        }
    }

    void pair(unsigned model, unsigned base, Reading r, HealthStatus status, bool difference) {
        const unsigned n = r.n;
        at(model) = base+10;
        at(model+1) = base + (status == HEALTH_REFUSED ? 64 : 63);
        if (status != HEALTH_FRESH || n > 999) return;
        if (r.decimal || n >= 100) {
            const unsigned prefix = r.negative ? 23 : difference ? 13 : 0;
            at(model) = base + (r.decimal ? (prefix ? prefix+30 : 33) : prefix) + n/100;
        } else if (difference || r.negative) {
            at(model) = base + (r.negative ? 12 : 11);
        }
        at(model+1) = base + (n < 10 && !r.decimal ? 65 : 75) + n%100;
    }

    int shown(unsigned index, int value) const {
        return index == 0 && unit.psi ? units::scaled(value, 145038, 10000) : value;
    }

    void comparison(unsigned i, HealthComparison r, int low, int span) {
        const bool decimal = i != 1;
        const bool refused = r.actual_status == HEALTH_REFUSED || r.target_status == HEALTH_REFUSED;
        const HealthStatus diff = r.paired ? HEALTH_FRESH : refused ? HEALTH_REFUSED : HEALTH_STALE;
        const bool bad = r.outside_tolerance;
        actual(54+3*i, bad ? 55700 : 55100, Reading(shown(i, r.actual), decimal), r.actual_status);
        pair(63+2*i, 55200, Reading(shown(i, r.target), decimal), r.target_status, false);
        pair(69+2*i, bad ? 55400 : 55200, Reading(shown(i, r.difference), decimal), diff, true);
        const unsigned lit = r.actual_status == HEALTH_FRESH ? level(r.actual-low, span, blades) : 0;
        for (unsigned j = 0; j < sectors; ++j) at(33+i*sectors+j) = dial::image(55006, j, lit);
        at(51+i) = r.target_status == HEALTH_FRESH ? 55055 + level(r.target-low, span, blades) : 55054;
    }

    void temperature(const HealthState& state, unsigned model, const Scale& scale) {
        const HealthStatus status = health_status(&state, scale.channel);
        const int v = health_temperature(&state, scale.channel);
        const bool valid = status == HEALTH_FRESH;
        number(model, valid && v >= scale.limit ? 55655 : 55640, 3, unit.fahrenheit ? units::fahrenheit(v) : v, valid);
        if (status == HEALTH_REFUSED)
            for (unsigned j = 0; j < 3; ++j) at(model+j) = 55654-j;
        at(model+3) = valid ? 55600 + scale.fill(v) : 55600;
    }

    void select(const HealthState& state, const units::Choice& shown_units) {
        unit = shown_units;
        at(31) = 55000 + unit.psi + 2 * unit.fahrenheit;
        at(32) = 55004 + unit.psi;
        const HealthComparison boost = health_compare(&state, HEALTH_BOOST);
        comparison(0, boost, 0, 200);
        comparison(1, health_compare(&state, HEALTH_RAIL), 0, 200);
        comparison(2, health_compare(&state, HEALTH_LAMBDA), 60, 80);
        static const Scale scales[] = {
#define SCALE(channel, label, low, working, limit) {channel, low, working, limit},
#include "apps/tuning-health/page/scales.inc"
#undef SCALE
        };
        for (unsigned i = 0; i < 3; ++i) temperature(state, 75+4*i, scales[i]);
        at(87) = boost.saturated && boost.target_status == HEALTH_FRESH ? 55093 : 55092;
    }
};
}
#endif
