// SPDX-License-Identifier: GPL-3.0-only
// display Health values in the selected units
#ifndef APPS_TUNING_HEALTH_READINGS_HPP
#define APPS_TUNING_HEALTH_READINGS_HPP
#include "apps/tuning-health/health/health.h"
#include "platform/sport-page/convert.hpp"
#include "platform/sport-page/images.hpp"
#include "platform/sport-page/units.hpp"

namespace sport_page {
template<unsigned last> struct Readings : ImageSet<31, last> {
    using ImageSet<31, last>::at;
    units::Choice unit;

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
            do {
                at(model+i) = base + (decimal && i == 2 ? 16 : 0) + n%10;
                n /= 10;
                ++i;
            } while (n || (decimal && i < 3));
            if (sign || value < 0) at(model+i) = base + (value < 0 ? 10 : 12);
        }
    }

    // hundredths of a bar in hundredths of a psi
    int shown(unsigned index, int value) const {
        return index == 0 && unit.psi ? units::scaled(value, 145038, 10000) : value;
    }
};
}
#endif
