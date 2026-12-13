// SPDX-License-Identifier: GPL-3.0-only
// exercise glyph positions, missing data, scale selection and saturated bars
#include "apps/boost-sport/page/models.hpp"
#include <assert.h>

int main() {
    sport_page::Models m;
    sport_page::Scales scales;
    const unsigned limits[] = {500, 600, 640, 700, 750, 800, 900, 1000};
    for (unsigned r = 0; r < 4; ++r) {
        for (unsigned t = 0; t < 8; ++t) {
            assert(scales.select(6000+r*1000, limits[t]));
            m.select(SportData(), scales);
            assert(m.at(59) == 55160+r && m.at(60) == 55164+t);
            assert(m.at(32) == 55011 && m.at(33) == 55012 && m.at(45) == 55050);
            assert(m.at(57) == 55200 && m.at(58) == 55400);
        }
    }
    assert(scales.select(8000, 600) && !scales.select(9000, 650) && scales.rpm == 8000);
    SportData d = {6800, 0, 610, 118, 150, SPORT_ALL};
    m.select(d, scales);
    assert(m.at(36) == 55013 && m.at(55) == 55121 && m.at(56) == 55150);
    assert(m.at(57) == 55319 && m.at(58) == 55551);
    d.nm = -999;
    d.coolant = -5;
    d.oil = 200;
    m.select(d, scales);
    assert(m.at(42) == 55035 && m.at(39) == 55034 && m.at(56) == 55130);
    assert(m.at(44) == 55050 && m.at(46) == 55045 && m.at(48) == 55053);
    assert(m.at(57) == 55201 && m.at(58) == 55561);
}
