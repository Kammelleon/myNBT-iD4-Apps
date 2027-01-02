// SPDX-License-Identifier: GPL-3.0-only
// the scale of the pressure in every style: up to 8 bar or 120 psi
#ifndef APPS_OIL_PRESSURE_OIL_SCALE_HPP
#define APPS_OIL_PRESSURE_OIL_SCALE_HPP
#include "apps/oil-pressure/oil/view.hpp"
#include "platform/sport-page/convert.hpp"
#include "platform/sport-page/images.hpp"
#include "platform/sport-page/units.hpp"

namespace oil {
struct Scale {
    enum { bar_end = 800, psi_end = 120 };  // hundredths of a bar and whole psi
    bool in_psi;

    explicit Scale(bool psi) : in_psi(psi) {}

    static int psi(int hundredths) { return units::scaled(hundredths, 145038, 1000000); }

    // lit parts out of count; a level stands at the number that is written
    unsigned level(const Value& v, unsigned count) const {
        if (!v.valid) return 0;
        typedef sport_page::ImageSet<0, 0> Images;
        return in_psi ? Images::level(psi(v.number), psi_end, count) : Images::level(v.number, bar_end, count);
    }

    // the part out of count, from 1, that a target falls on; 0 for none
    unsigned tile(const Value& v, unsigned count) const {
        const unsigned lit = level(v, count);
        return !v.valid ? 0 : lit ? lit : 1;
    }
};
}
#endif
