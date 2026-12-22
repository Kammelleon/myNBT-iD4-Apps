// SPDX-License-Identifier: GPL-3.0-only
// tank scale and warning thresholds in the car's metric units
#ifndef APPS_TRIP_AND_FUEL_READINGS_HPP
#define APPS_TRIP_AND_FUEL_READINGS_HPP
#include "apps/trip-and-fuel/page/page.hpp"
#include "platform/sport-page/dial.hpp"
#include "platform/sport-page/images.hpp"

namespace trip {
struct Readings : sport_page::ImageSet<31, 87> {
    enum { size = 87 - start + 1 };

    static bool cold(const Value& outside10) { return outside10.stamp && outside10.value <= 30; }

    void blades(unsigned model, unsigned base, unsigned sectors, unsigned lit) {
        for (unsigned i = 0; i < sectors; ++i) at(model+i) = sport_page::dial::image(base, i, lit);
    }

    void tank(const Value& litres, const units::Choice& u, unsigned model, unsigned normal, unsigned red,
              unsigned first, unsigned base) {
        const bool low = litres.stamp && litres.value <= 10;
        number(model, low ? red : normal, 2, volume(litres.value, u), litres.stamp);
        const unsigned lit = level(litres.stamp ? litres.value : 0, 80, 6*sport_page::dial::blades);
        blades(first, base, 6, lit);
    }
};
}
#endif
