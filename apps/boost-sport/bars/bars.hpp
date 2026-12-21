// SPDX-License-Identifier: GPL-3.0-only
// select installed glyphs, blades and numbers for the design with two bars
#ifndef APPS_BOOST_SPORT_BARS_BARS_HPP
#define APPS_BOOST_SPORT_BARS_BARS_HPP
#include "apps/boost-sport/ranges.hpp"
#include "platform/sport-page/convert.hpp"
#include "platform/sport-page/dial.hpp"
#include "platform/sport-page/images.hpp"
#include "platform/sport-page/units.hpp"
#include "platform/sport-reader/sport-reader.h"

namespace sport_page {
struct Models : ImageSet<31, 77> {
    // both bars have the same sector images
    void bar(unsigned model, unsigned lit) {
        for (unsigned i = 0; i < dial::sectors; ++i) at(model + i) = dial::image(55010, i, lit);
    }

    // a number from the left with its unit right after it; units has one image per count of characters
    void measured(unsigned model, unsigned glyphs, unsigned cells, int value, bool valid, unsigned units) {
        number(model, glyphs, cells, value, valid, model + cells);
        at(model + cells) += units - (glyphs + 12);
    }

    void temperature(unsigned model, int celsius, bool valid, int red, bool fahrenheit) {
        const unsigned glyphs = valid && celsius >= red ? 55200 : 55180;
        measured(model, glyphs, 3, fahrenheit ? units::fahrenheit(celsius) : celsius, valid,
                 fahrenheit ? 55195 : 55192);
    }

    void select(const SportData& d, const Scales& scales, const units::Choice& unit) {
        const bool rpm = d.valid & SPORT_RPM, nm = d.valid & SPORT_NM, kmh = d.valid & SPORT_KMH;
        at(31) = 55000 + unit.miles;
        at(32) = 55002 + unit.miles;
        bar(33, level(rpm ? d.rpm : 0, scales.rpm, dial::count));
        bar(41, level(nm ? d.nm : 0, scales.nm, dial::count));
        at(49) = scales.rpmLabel;
        at(50) = scales.nmLabel + 8 * unit.pound_feet;
        measured(51, 55130, 4, d.rpm, rpm, 55142);
        measured(56, 55130, 4, unit.pound_feet ? units::pound_feet(d.nm) : d.nm, nm, unit.pound_feet ? 55150 : 55146);
        const int speed = unit.miles ? units::mph(d.kmh) : d.kmh;
        centered(61, 55160, 3, speed, kmh);
        // beside the split screen, from the right
        number(66, 55130, 3, speed, kmh);
        temperature(70, d.coolant, d.valid & SPORT_COOLANT, coolant_red, unit.fahrenheit);
        temperature(74, d.oil, d.valid & SPORT_OIL, oil_red, unit.fahrenheit);
        at(69) = 55004;
    }
};
}
#endif
