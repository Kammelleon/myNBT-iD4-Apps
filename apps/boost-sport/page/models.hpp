// SPDX-License-Identifier: GPL-3.0-only
// select installed glyphs, tracks and labels for the Classic image models
#ifndef APPS_BOOST_SPORT_PAGE_MODELS_HPP
#define APPS_BOOST_SPORT_PAGE_MODELS_HPP
#include "platform/sport-reader/sport-reader.h"

namespace sport_page {
struct Scales {
    unsigned rpm, nm, rpmLabel, nmLabel;

    bool select(unsigned r, unsigned t) {
        const unsigned limits[] = {500, 600, 640, 700, 750, 800, 900, 1000};
        if (r < 6000 || r > 9000 || r % 1000) return false;
        for (unsigned i = 0; i < 8; ++i) {
            if (limits[i] != t) continue;
            rpm = r;
            nm = t;
            rpmLabel = 55160 + (r - 6000) / 1000;
            nmLabel = 55164 + i;
            return true;
        }
        return false;
    }
};

template<unsigned first, unsigned last> struct ImageSet {
    enum { start = first };
    unsigned ids[last - first + 1];

    unsigned& at(unsigned model) { return ids[model - first]; }

    void number(unsigned model, unsigned base, unsigned cells, int value, bool valid, unsigned caption = 0) {
        const bool sign = valid && value < 0;
        unsigned digits = !valid ? 0 : sign ? -value : value;
        unsigned count = 1 + sign;
        for (unsigned n = digits; n >= 10; n /= 10) ++count;
        if (count > cells) count = cells;
        if (caption) at(caption) = base + 11 + count;
        for (unsigned i = 0; i < cells; ++i) {
            unsigned glyph = 11;
            if (i < count) {
                glyph = !valid || (sign && i+1 == count) ? 10 : digits % 10;
                digits /= 10;
            }
            at(model + (caption && i < count ? count-1-i : i)) = base + glyph;
        }
    }

    static unsigned level(int value, unsigned limit, unsigned count) {
        if (value <= 0) return 0;
        if (unsigned(value) >= limit) return count;
        return (value * count + limit/2) / limit;
    }

};

struct Models : ImageSet<32, 56> {
    static unsigned temperature(int value, bool valid, int red) {
        if (!valid || value <= 40) return 55200;
        const unsigned band = value >= red ? 2 : value >= 80 ? 1 : 0;
        return 55200 + 33 * band + level(value - 40, 120, 32);
    }

    void select(const SportData& d, const Scales& scales) {
        number(32, 55001, 4, d.rpm, d.valid & SPORT_RPM, 49);
        number(36, 55017, 3, d.kmh, d.valid & SPORT_KMH);
        number(39, 55029, 4, d.nm, d.valid & SPORT_NM, 50);
        number(43, 55045, 3, d.coolant, d.valid & SPORT_COOLANT);
        number(46, 55045, 3, d.oil, d.valid & SPORT_OIL);
        at(51) = 55100 + level(d.valid & SPORT_RPM ? d.rpm : 0, scales.rpm, 40);
        at(52) = 55300 + level(d.valid & SPORT_NM ? d.nm : 0, scales.nm, 30);
        at(53) = temperature(d.coolant, d.valid & SPORT_COOLANT, 117);
        at(54) = temperature(d.oil, d.valid & SPORT_OIL, 150);
        at(55) = scales.rpmLabel;
        at(56) = scales.nmLabel;
    }
};
}
#endif
