// SPDX-License-Identifier: GPL-3.0-only
// select Health numbers, blade sectors and target markers
#ifndef APPS_TUNING_HEALTH_GAUGES_HPP
#define APPS_TUNING_HEALTH_GAUGES_HPP
#include "apps/tuning-health/readings.hpp"

namespace sport_page {
struct Dials : Readings<82> {
    enum { ceiling = 81, last_digit = 82, max_label = 55092, diesel_looks = 55380 };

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

    // four digits lie half a cell to the left around the same center, the last one in a cell of its own
    void rail(HealthComparison r, unsigned base) {
        const unsigned n = r.actual, half = base+33;
        const bool wide = r.actual_status == HEALTH_FRESH && r.actual >= 1000 && r.actual <= 9999;
        actual(57, base, Reading(r.actual, false), r.actual_status);
        at(last_digit) = wide ? half + n%10 : base+11;
        if (!wide) return;
        at(57) = half + n/10%10;
        at(58) = half + n/100%10;
        at(59) = half + n/1000;
    }

    void target(unsigned model, Reading r, HealthStatus status) {
        const unsigned n = r.n;
        at(model) = 55210;
        at(model+1) = status == HEALTH_REFUSED ? 55243 : 55242;
        if (status != HEALTH_FRESH || n > 2999) return;
        if (n >= 1000) {
            at(model) = 55354-10 + n/100;
        } else if (r.decimal || n >= 100) {
            const unsigned prefix = r.decimal ? (r.negative ? 32 : 22) : (r.negative ? 12 : 0);
            at(model) = 55200 + prefix + n/100;
        } else if (r.negative) {
            at(model) = 55211;
        }
        at(model+1) = (n < 10 && !r.decimal ? 55244 : 55254) + n%100;
    }

    void comparison(unsigned i, HealthComparison r, HealthSpan scale) {
        const bool decimal = i != 1;
        const unsigned base = r.outside_tolerance ? 55700 : 55100;
        if (i == 1) rail(r, base);
        else actual(54+3*i, base, Reading(shown(i, r.actual), decimal), r.actual_status);
        target(63+2*i, Reading(shown(i, r.target), decimal), r.target_status);
        if (r.no_target) at(64+2*i) = 55210;
        const unsigned lit = r.actual_status == HEALTH_FRESH ? level(r.actual-scale.low, scale.span, blades) : 0;
        for (unsigned j = 0; j < sectors; ++j) at(33+i*sectors+j) = dial::image(55006, j, lit);
        at(51+i) = r.target_status == HEALTH_FRESH ? 55055 + level(r.target-scale.low, scale.span, blades) : 55054;
    }

    void temperature(const HealthState& state, unsigned index, const Scale& scale) {
        const unsigned model = 69+4*index;
        const HealthStatus status = health_status(&state, scale.channel);
        const int v = health_temperature(&state, scale.channel);
        const bool valid = status == HEALTH_FRESH;
        number(model, valid && v >= scale.limit ? 55655 : 55640, 3, unit.fahrenheit ? units::fahrenheit(v) : v, valid);
        if (status == HEALTH_REFUSED)
            for (unsigned j = 0; j < 3; ++j) at(model+j) = 55654-j;
        at(model+3) = valid ? 55600 + scale.fill(v) : 55600;
    }
};
typedef HealthModels<Dials> Models;
}
#endif
