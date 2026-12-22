// SPDX-License-Identifier: GPL-3.0-only
// native text and frame selections on the full and split rings
#include "apps/boost-and-torque/basic/basic.hpp"
#include <assert.h>

using namespace page_values;

int main() {
    Display d = Display();
    units::Car car = {1, 1, 1, 1, 3, true};
    d.dials[boost].valid = d.dials[torque].valid = true;
    d.dials[boost].lit = 11;
    d.dials[torque].lit = 19;
    d.dials[boost].value = 53;
    d.dials[torque].value = 387;
    d.render(units::resolve(units::metric, car));
    assert(d.value(0).image == 55011 && d.value(1).image == 55019);
    assert(d.value(2).image == 55111 && d.value(3).image == 55119);
    assert(!strcmp(d.value(4).text, "0.53") && !strcmp(d.value(5).text, "387"));
    assert(!strcmp(d.value(6).text, "Boost (bar)") && !strcmp(d.value(7).text, "Torque (Nm)"));
    assert(!strcmp(d.value(12).text, "2") && !strcmp(d.value(17).text, "800"));
    d.dials[boost].value = -90;
    d.render(units::resolve(units::automatic, car));
    assert(!strcmp(d.value(4).text, "-9.0") && !strcmp(d.value(6).text, "Boost (psi)"));
    assert(!strcmp(d.value(10).text, "14.5") && !strcmp(d.value(17).text, "800"));
    d.dials[torque].value = -9;
    d.render(units::resolve(units::imperial, car));
    assert(!strcmp(d.value(5).text, "-9") && !strcmp(d.value(7).text, "Torque (lb-ft)"));
    assert(!strcmp(d.value(17).text, "590") && d.value(3).image == 55119);
}
