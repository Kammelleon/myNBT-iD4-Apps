// SPDX-License-Identifier: GPL-3.0-only
// scales, blades and centered digits in both dial sizes
#include "apps/boost-and-torque/gauges/gauges.hpp"
#include <assert.h>

using namespace page_values;

int main() {
    Display d = Display();
    units::Car car = {1, 1, 1, 1, 3, true};
    d.render(units::resolve(units::metric, car));
    assert(d.at(53) == 55078 && d.at(59) == 55100 && d.at(83) == 55198 && d.at(89) == 55220);
    d.dials[boost].valid = d.dials[torque].valid = true;
    d.dials[boost].lit = d.dials[torque].lit = 31;
    for (unsigned layout = 0; layout < 2; ++layout) {
        const unsigned f = 31 + 30*layout, b = 55000 + 120*layout;
        d.dials[boost].value = 128;
        d.dials[torque].value = 520;
        d.render(units::resolve(units::metric, car));
        assert(d.at(f) == b && d.at(f+1) == b+2);
        assert(d.at(f+18) == b+106 && d.at(f+20) == b+101 && d.at(f+22) == b+70);
        assert(d.at(f+27) == b+81 && d.at(f+28) == b+92 && d.at(f+29) == b+98);
        for (unsigned i = 0; i < 8; ++i) {
            const unsigned expected[] = {11, 19, 27, 35, 43, 45, 52, 60};
            assert(d.at(f+2+i) == b+expected[i] && d.at(f+10+i) == b+expected[i]);
        }
        d.dials[boost].value = 77;
        d.render(units::resolve(units::automatic, car));
        assert(d.at(f) == b+1 && d.at(f+1) == b+2 && d.at(f+24) == b+87 && d.at(f+25) == b+97);
        d.dials[boost].value = -371;
        d.dials[torque].value = 1475;
        d.render(units::resolve(units::imperial, car));
        assert(d.at(f) == b+1 && d.at(f+1) == b+3 && d.at(f+23) == b+78 && d.at(f+25) == b+87);
        assert(d.at(f+18) == b+69 && d.at(f+21) == b+73);
    }
}
