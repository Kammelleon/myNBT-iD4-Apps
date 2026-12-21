// SPDX-License-Identifier: GPL-3.0-only
// select Health numbers, blade sectors and target markers
#ifndef APPS_TUNING_HEALTH_PAGE_MODELS_HPP
#define APPS_TUNING_HEALTH_PAGE_MODELS_HPP
#include "apps/tuning-health/readings.hpp"

namespace sport_page {
struct Dials : Readings<81> {
    enum { ceiling = 81, max_label = 55092 };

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

    void target(unsigned model, Reading r, HealthStatus status) {
        const unsigned n = r.n;
        at(model) = 55210;
        at(model+1) = status == HEALTH_REFUSED ? 55243 : 55242;
        if (status != HEALTH_FRESH || n > 999) return;
        if (r.decimal || n >= 100) {
            const unsigned prefix = r.decimal ? (r.negative ? 32 : 22) : (r.negative ? 12 : 0);
            at(model) = 55200 + prefix + n/100;
        } else if (r.negative) {
            at(model) = 55211;
        }
        at(model+1) = (n < 10 && !r.decimal ? 55244 : 55254) + n%100;
    }

    void comparison(unsigned i, HealthComparison r, int low, int span) {
        const bool decimal = i != 1;
        const bool bad = r.outside_tolerance;
        actual(54+3*i, bad ? 55700 : 55100, Reading(shown(i, r.actual), decimal), r.actual_status);
        target(63+2*i, Reading(shown(i, r.target), decimal), r.target_status);
        const unsigned lit = r.actual_status == HEALTH_FRESH ? level(r.actual-low, span, blades) : 0;
        for (unsigned j = 0; j < sectors; ++j) at(33+i*sectors+j) = dial::image(55006, j, lit);
        at(51+i) = r.target_status == HEALTH_FRESH ? 55055 + level(r.target-low, span, blades) : 55054;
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
