// SPDX-License-Identifier: GPL-3.0-only
// blade levels, units, decimal points and the installed empty state
#include "apps/boost-and-torque/bars/bars.hpp"
#include <assert.h>

using namespace page_values;

static void value(Display& d, unsigned first, unsigned a, unsigned b, unsigned c, unsigned e, unsigned unit) {
    assert(d.at(first) == a && d.at(first+1) == b && d.at(first+2) == c && d.at(first+3) == e);
    assert(d.at(first+4) == unit);
}

int main() {
    Display d = Display();
    units::Choice unit = units::metric_units();
    d.render(unit);
    assert(d.start == 31 && d.count == 44 && d.at(31) == 55000 && d.at(32) == 55004);
    value(d, 49, 55150, 55151, 55151, 55151, 55172);
    value(d, 70, 55150, 55151, 55151, 55151, 55180);
    for (unsigned lit = 0; lit <= 48; ++lit) {
        d.dials[boost].lit = d.dials[torque].lit = lit;
        d.render(unit);
        for (unsigned i = 0; i < 8; ++i) {
            const unsigned n = lit <= 6*i ? 0 : lit > 6*i+6 ? 7 : lit-6*i;
            assert(d.at(33+i) == 55010+8*i+n && d.at(41+i) == 55074+8*i+n);
            assert(d.at(54+i) == d.at(33+i) && d.at(62+i) == d.at(41+i));
        }
    }
    d.dials[boost].valid = d.dials[torque].valid = true;
    d.dials[boost].value = 128;
    d.dials[torque].value = 520;
    d.render(unit);
    value(d, 49, 55153, 55164, 55170, 55151, 55174);
    value(d, 70, 55145, 55142, 55140, 55151, 55182);
    d.dials[boost].value = -256;
    d.dials[torque].value = -999;
    d.render(unit);
    value(d, 49, 55150, 55154, 55167, 55168, 55175);
    value(d, 70, 55150, 55149, 55149, 55149, 55183);
    unit.psi = unit.pound_feet = true;
    d.dials[boost].value = -371;
    d.dials[torque].value = 1475;
    d.render(unit);
    value(d, 49, 55150, 55143, 55159, 55163, 55179);
    value(d, 70, 55141, 55144, 55147, 55145, 55187);
}
