// SPDX-License-Identifier: GPL-3.0-only
// left-aligned readings with warning colours and independent target markers
#ifndef APPS_TUNING_HEALTH_BARS_HPP
#define APPS_TUNING_HEALTH_BARS_HPP
#include "apps/tuning-health/readings.hpp"

namespace sport_page {
struct Bars : Readings<70> {
    enum { ceiling = 70, max_label = 55312, diesel_looks = 55320 };

    void digits(unsigned model, unsigned base, unsigned cells, Reading r, HealthStatus status, bool left) {
        for (unsigned i = 0; i < cells; ++i) at(model+i) = base+11;
        if (status == HEALTH_REFUSED) {
            for (unsigned i = 0; i < 3; ++i) at(model+i) = base + (left ? 12+i : 14-i);
            return;
        }
        unsigned count = r.decimal ? 3 : r.n >= 1000 ? 4 : r.n >= 100 ? 3 : r.n >= 10 ? 2 : 1;
        if (status != HEALTH_FRESH || r.n > 9999 || count+r.negative > cells) {
            at(model) = base+10;
            return;
        }
        if (r.negative) at(model + (left ? 0 : count)) = base+10;
        for (unsigned i = 0; i < count; ++i, r.n /= 10) {
            const unsigned shift = !r.decimal ? 0 : i == 2 ? 15 : left ? 25 : 0;
            at(model + (left ? count+r.negative-1-i : i)) = base + shift + r.n%10;
        }
    }

    void comparison(unsigned i, HealthComparison r, HealthSpan scale) {
        const unsigned model = 33 + 10*i;
        const unsigned cells = i == 2 ? 3 : 4;
        const unsigned base = r.outside_tolerance && r.actual_status == HEALTH_FRESH ? 55045 : 55010;
        digits(model, base, cells, Reading(shown(i, r.actual), i != 1), r.actual_status, true);
        digits(model+cells, 55080, cells, Reading(shown(i, r.target), i != 1), r.target_status, false);
        for (unsigned j = 0; r.no_target && j < cells; ++j) at(model+cells+j) = 55080+11;
        const unsigned bar = model + 2*cells;
        at(bar) = 55170 + (r.actual_status == HEALTH_FRESH ? level(r.actual-scale.low, scale.span, blades) : 0);
        at(bar+1) = 55210 + (r.target_status == HEALTH_FRESH ? 1 + level(r.target-scale.low, scale.span, 100) : 0);
    }

    void temperature(const HealthState& state, unsigned i, const Scale& scale) {
        const HealthStatus status = health_status(&state, scale.channel);
        const int c = health_temperature(&state, scale.channel);
        const unsigned base = status != HEALTH_FRESH ? 55105 : c >= scale.limit ? 55132 :
                              c < scale.working ? 55120 : 55105;
        const Reading value(unit.fahrenheit ? units::fahrenheit(c) : c, false);
        digits(61+3*i, base, 3, value, status, false);
    }
};
typedef HealthModels<Bars> Models;
}
#endif
