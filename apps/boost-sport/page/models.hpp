// SPDX-License-Identifier: GPL-3.0-only
// select installed glyphs, tracks and labels for the Classic image models
#ifndef APPS_BOOST_SPORT_PAGE_MODELS_HPP
#define APPS_BOOST_SPORT_PAGE_MODELS_HPP
#include "platform/sport-page/convert.hpp"
#include "platform/sport-page/dial.hpp"
#include "platform/sport-page/images.hpp"
#include "platform/sport-page/units.hpp"
#include "platform/sport-reader/sport-reader.h"

namespace sport_page {
struct Scales {
    unsigned rpm, nm, rpmLabel, nmLabel;  // the numbers on each dial; those in lb-ft come 8 ids after Nm

    bool select(unsigned r, unsigned t) {
        const unsigned limits[] = {500, 600, 640, 700, 750, 800, 900, 1000};
        if (r < 6000 || r > 9000 || r % 1000) return false;
        for (unsigned i = 0; i < 8; ++i) {
            if (limits[i] != t) continue;
            rpm = r;
            nm = t;
            rpmLabel = 55100 + (r - 6000) / 1000;
            nmLabel = 55104 + i;
            return true;
        }
        return false;
    }
};

// backdrops for each mix of speed and temperature units; the torque unit has its own caption and numbers
struct Models : ImageSet<31, 85> {
    enum { coolant_red = 117, oil_red = 150, red_glyphs = 15 };

    // the same sector images serve both dials
    void ring(unsigned model, unsigned lit) {
        for (unsigned i = 0; i < dial::sectors; ++i) at(model + i) = dial::image(55010, i, lit);
    }

    void temperature(unsigned model, int celsius, bool valid, int red, bool fahrenheit) {
        const unsigned base = 55175 + (valid && celsius >= red ? red_glyphs : 0);
        centered(model, base, 3, fahrenheit ? units::fahrenheit(celsius) : celsius, valid);
    }

    void select(const SportData& d, const Scales& scales, const units::Choice& unit) {
        const unsigned look = unit.miles + 2 * unit.fahrenheit;
        const bool rpm = d.valid & SPORT_RPM, nm = d.valid & SPORT_NM, kmh = d.valid & SPORT_KMH;
        at(31) = 55000 + look;
        at(32) = 55004 + look;
        ring(33, level(rpm ? d.rpm : 0, scales.rpm, dial::count));
        ring(41, level(nm ? d.nm : 0, scales.nm, dial::count));
        at(49) = scales.rpmLabel;
        at(50) = scales.nmLabel + 8 * unit.pound_feet;
        at(51) = 55120 + unit.pound_feet;
        centered(52, 55130, 4, d.rpm, rpm);
        centered(59, 55130, 4, unit.pound_feet ? units::pound_feet(d.nm) : d.nm, nm);
        const int speed = unit.miles ? units::mph(d.kmh) : d.kmh;
        centered(66, 55145, 3, speed, kmh);
        centered(71, 55160, 3, speed, kmh);
        temperature(76, d.coolant, d.valid & SPORT_COOLANT, coolant_red, unit.fahrenheit);
        temperature(81, d.oil, d.valid & SPORT_OIL, oil_red, unit.fahrenheit);
    }
};
}
#endif
