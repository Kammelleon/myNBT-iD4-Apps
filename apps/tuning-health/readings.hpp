// SPDX-License-Identifier: GPL-3.0-only
// display Health values in the selected units
#ifndef APPS_TUNING_HEALTH_READINGS_HPP
#define APPS_TUNING_HEALTH_READINGS_HPP
#include "apps/tuning-health/health/health.h"
#include "platform/sport-page/convert.hpp"
#include "platform/sport-page/images.hpp"
#include "platform/sport-page/dial.hpp"
#include "platform/sport-page/units.hpp"

namespace sport_page {
template<unsigned last, class Set = ImageSet<31, last> > struct Readings : Set {
    using Set::at;
    enum { sectors = 6, blades = sectors * dial::blades };
    units::Choice unit;

    struct Scale {
        HealthChannel channel;
        int low, working, limit;

        unsigned fill(int v) const {
            if (v >= limit) return blades+1;
            if (v <= working) return ImageSet<31, last>::level(v-low, working-low, blades/2);
            return blades/2 + ImageSet<31, last>::level(v-working, limit-working, blades/2);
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

    static const Scale& scale(unsigned i) {
        static const Scale scales[] = {
#define SCALE(channel, label, low, working, limit) {channel, low, working, limit},
#include "apps/tuning-health/scales.inc"
#undef SCALE
        };
        return scales[i];
    }

    // hundredths of a bar in hundredths of a psi
    int shown(unsigned index, int value) const {
        return index == 0 && unit.psi ? units::scaled(value, 145038, 10000) : value;
    }
};

template<class Layout> struct HealthModels : Layout {
    void select(const HealthState& state, const units::Choice& choice) {
        this->unit = choice;
        const unsigned looks = state.diesel ? unsigned(Layout::diesel_looks) : 55000;
        this->at(31) = looks + choice.psi + 2*choice.fahrenheit;
        this->at(32) = looks + 4 + choice.psi;
        const HealthComparison boost = health_compare(&state, HEALTH_BOOST);
        this->comparison(0, boost, health_span(&state, HEALTH_BOOST));
        this->comparison(1, health_compare(&state, HEALTH_RAIL), health_span(&state, HEALTH_RAIL));
        this->comparison(2, health_compare(&state, HEALTH_LAMBDA), health_span(&state, HEALTH_LAMBDA));
        for (unsigned i = 0; i < 3; ++i) this->temperature(state, i, this->scale(i));
        this->at(Layout::ceiling) = Layout::max_label + (boost.saturated && boost.target_status == HEALTH_FRESH);
    }
};
}
#endif
