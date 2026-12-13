// SPDX-License-Identifier: GPL-3.0-only
// select installed glyphs, tracks and labels for the Classic image models
#ifndef APPS_BOOST_SPORT_PAGE_MODELS_HPP
#define APPS_BOOST_SPORT_PAGE_MODELS_HPP
#include "apps/boost-sport/metrics/metrics.h"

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

struct Models {
    enum { first = 32, last = 60 };
    unsigned ids[last - first + 1];

    unsigned& at(unsigned model) { return ids[model - first]; }

    void number(unsigned model, unsigned base, unsigned cells, int value, bool valid, int step = 1) {
        bool sign = valid && value < 0;
        unsigned digits = sign ? -value : value;
        for (unsigned i = 0; i < cells; ++i) {
            unsigned glyph = 11;
            if (valid && (digits || !i)) {
                glyph = digits % 10;
                digits /= 10;
            } else if (sign || (!valid && !i)) {
                glyph = 10;
                sign = false;
            }
            at(model) = base + glyph;
            model += step;
        }
    }

    unsigned temperature(unsigned model, int value, bool valid) {
        unsigned count = !valid ? 1 : (value < -9 || value >= 100) ? 3 : (value < 0 || value >= 10) ? 2 : 1;
        for (unsigned i = 0; i < 5; ++i) at(model+i) = 55051;
        number(model+1+count, 55040, count, value, valid, -2);
        at(model+5) = 55051 + count;
        return !valid ? 0 : value < 0 ? 1 : value > 160 ? 161 : value + 1;
    }

    static unsigned level(int value, unsigned limit, unsigned count) {
        if (value <= 0) return 0;
        if (unsigned(value) >= limit) return count;
        return (value * count + limit/2) / limit;
    }

    void select(const SportData& d, const Scales& scales) {
        number(32, 55001, 4, d.rpm, d.valid & SPORT_RPM);
        number(36, 55013, 3, d.kmh, d.valid & SPORT_KMH);
        number(39, 55025, 4, d.nm, d.valid & SPORT_NM);
        at(55) = 55100 + level(d.valid & SPORT_RPM ? d.rpm : 0, scales.rpm, 25);
        at(56) = 55130 + level(d.valid & SPORT_NM ? d.nm : 0, scales.nm, 20);
        at(57) = 55200 + temperature(43, d.coolant, d.valid & SPORT_COOLANT);
        at(58) = 55400 + temperature(49, d.oil, d.valid & SPORT_OIL);
        at(59) = scales.rpmLabel;
        at(60) = scales.nmLabel;
    }
};
}
#endif
