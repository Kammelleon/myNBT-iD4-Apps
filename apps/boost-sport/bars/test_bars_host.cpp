// SPDX-License-Identifier: GPL-3.0-only
// numbers with their units, missing data, units and the sectors of both bars
#include "apps/boost-sport/bars/bars.hpp"
#include <assert.h>

using sport_page::Models;
using sport_page::Scales;

// the glyphs from the first model on, 10 for a minus sign and 11 for a blank
static void shows(Models& m, unsigned model, unsigned glyphs, const char* text) {
    for (unsigned i = 0; text[i]; ++i)
        assert(m.at(model+i) == glyphs + (text[i] == ' ' ? 11 : text[i] == '-' ? 10 : unsigned(text[i] - '0')));
}

static void bar(Models& m, unsigned model, unsigned lit) {
    for (unsigned i = 0; i < 8; ++i)
        assert(m.at(model+i) - 55010 - 8*i == (lit > 6*i + 6 ? 7 : lit > 6*i ? lit - 6*i : 0));
}

static void imperial(Models& m, const Scales& scales) {
    SportData d = {4500, 120, 520, 95, 150, SPORT_ALL};
    const units::Choice unit = {true, true, true, true, units::mpg_us};
    m.select(d, scales, unit);
    assert(m.at(31) == 55001 && m.at(32) == 55003 && m.at(50) == 55115);
    shows(m, 56, 55130, "384 ");
    assert(m.at(55) == 55145 && m.at(60) == 55152);
    shows(m, 61, 55160, "   75");
    shows(m, 66, 55130, "57 ");
    shows(m, 70, 55180, "203");
    shows(m, 74, 55200, "302");
    assert(m.at(73) == 55197 && m.at(77) == 55197);
}

int main() {
    Models m;
    Scales scales;
    assert(scales.select(8000, 700));
    m.select(SportData(), scales, units::metric_units());
    assert(m.at(31) == 55000 && m.at(32) == 55002 && m.at(49) == 55102 && m.at(50) == 55107 && m.at(69) == 55004);
    shows(m, 51, 55130, "-   ");
    shows(m, 61, 55160, " -   ");
    shows(m, 66, 55130, "-  ");
    shows(m, 70, 55180, "-  ");
    assert(m.at(55) == 55142 && m.at(60) == 55146 && m.at(73) == 55192 && m.at(77) == 55192);
    bar(m, 33, 0);
    bar(m, 41, 0);
    SportData d = {6399, 123, 520, 95, 105, SPORT_ALL};
    m.select(d, scales, units::metric_units());
    shows(m, 51, 55130, "6399");
    shows(m, 56, 55130, "520 ");
    shows(m, 61, 55160, "123  ");
    shows(m, 66, 55130, "321");
    shows(m, 70, 55180, "95 ");
    shows(m, 74, 55180, "105");
    assert(m.at(55) == 55145 && m.at(60) == 55148 && m.at(73) == 55193 && m.at(77) == 55194);
    bar(m, 33, 38);
    bar(m, 41, 36);
    d.nm = -999;
    d.coolant = 117;
    d.oil = -40;
    m.select(d, scales, units::metric_units());
    shows(m, 56, 55130, "-999");
    shows(m, 70, 55200, "117");
    shows(m, 74, 55180, "-40");
    assert(m.at(60) == 55149 && m.at(73) == 55194);
    bar(m, 41, 0);
    imperial(m, scales);
}
