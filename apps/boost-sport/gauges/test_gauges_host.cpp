// SPDX-License-Identifier: GPL-3.0-only
// exercise centered numbers, missing data, scale selection, units and the sectors of both dials
#include "apps/boost-sport/gauges/gauges.hpp"
#include <assert.h>

using sport_page::Models;
using sport_page::Scales;

// the glyphs of one number in both of its rows, 11 for a blank and 10 for a minus sign
static void shows(Models& m, unsigned model, unsigned base, unsigned cells, const char* wide, const char* narrow) {
    for (unsigned i = 0; i < 2*cells - 1; ++i) {
        const char c = i < cells ? wide[i] : narrow[i-cells];
        assert(m.at(model+i) == base + (c == ' ' ? 11 : c == '-' ? 10 : unsigned(c - '0')));
    }
}

// every sector before the leading blade is all lit, every one after it dark
static void ring(Models& m, unsigned model, unsigned lit) {
    for (unsigned i = 0; i < 8; ++i) {
        const unsigned state = m.at(model+i) - 55010 - 8*i;
        assert(state == (lit > 6*i + 6 ? 7 : lit > 6*i ? lit - 6*i : 0));
    }
}

static void imperial(Models& m, Scales& scales) {
    SportData d = {4500, 120, 520, 95, 105, SPORT_ALL};
    assert(scales.select(8000, 600));
    units::Choice unit = {true, true, true, true, units::mpg_us};
    m.select(d, scales, unit);
    assert(m.at(31) == 55003 && m.at(32) == 55007 && m.at(50) == 55113 && m.at(51) == 55121);
    shows(m, 66, 55145, 3, "   ", "75");
    shows(m, 59, 55130, 4, "    ", "384");
    shows(m, 76, 55175, 3, "203", "  ");
    ring(m, 41, 42);
    // miles with Celsius and Nm, as a British car is set
    unit = units::metric_units();
    unit.miles = true;
    m.select(d, scales, unit);
    assert(m.at(31) == 55001 && m.at(32) == 55005 && m.at(50) == 55105 && m.at(51) == 55120);
}

int main() {
    Models m;
    Scales scales;
    const unsigned limits[] = {500, 600, 640, 700, 750, 800, 900, 1000};
    for (unsigned r = 0; r < 4; ++r) {
        for (unsigned t = 0; t < 8; ++t) {
            assert(scales.select(6000+r*1000, limits[t]));
            m.select(SportData(), scales, units::metric_units());
            assert(m.at(49) == 55100+r && m.at(50) == 55104+t);
            shows(m, 52, 55130, 4, "    ", " - ");
            shows(m, 66, 55145, 3, " - ", "  ");
            ring(m, 33, 0);
            ring(m, 41, 0);
        }
    }
    assert(scales.select(8000, 600) && !scales.select(9000, 650) && scales.rpm == 8000);
    SportData d = {4500, 120, 520, 95, 105, SPORT_ALL};
    m.select(d, scales, units::metric_units());
    assert(m.at(31) == 55000 && m.at(32) == 55004);
    shows(m, 52, 55130, 4, "4500", "   ");
    shows(m, 59, 55130, 4, "    ", "520");
    shows(m, 66, 55145, 3, "120", "  ");
    shows(m, 71, 55160, 3, "120", "  ");
    shows(m, 76, 55175, 3, "   ", "95");
    shows(m, 81, 55175, 3, "105", "  ");
    ring(m, 33, 27);
    ring(m, 41, 42);
    d.rpm = 850;
    d.kmh = 7;
    d.nm = -999;
    d.coolant = 117;
    d.oil = 149;
    m.select(d, scales, units::metric_units());
    shows(m, 52, 55130, 4, "    ", "850");
    shows(m, 59, 55130, 4, "-999", "   ");
    shows(m, 66, 55145, 3, " 7 ", "  ");
    shows(m, 76, 55190, 3, "117", "  ");
    shows(m, 81, 55175, 3, "149", "  ");
    ring(m, 41, 0);
    d.nm = 45;
    d.rpm = 9000;
    d.coolant = -5;
    d.oil = 150;
    m.select(d, scales, units::metric_units());
    shows(m, 59, 55130, 4, " 45 ", "   ");
    shows(m, 76, 55175, 3, "   ", "-5");
    shows(m, 81, 55190, 3, "150", "  ");
    ring(m, 33, 48);
    imperial(m, scales);
}
