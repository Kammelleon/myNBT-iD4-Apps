// SPDX-License-Identifier: GPL-3.0-only
// M Bars for a manual gearbox: charge air on the third bar
#define MANUAL_GEARBOX
#include "apps/engine-temperatures/bars/bars.hpp"
#include <assert.h>

using namespace sport_page;

int main() {
    ThermalPanel panel(false);
    assert(panel.start == 200 && panel.count == 37);
    const SportData data = {0, 0, 0, 96, 108, SPORT_COOLANT | SPORT_OIL};
    Sample air = {1000, 38}, gearbox = {1000, 84};
    panel.engine(data);
    panel.diagnostics(air, gearbox);
    assert(panel.at(200) == 55500 && panel.at(201) == 55502 && panel.at(220) == 55176);
    assert(panel.at(216) == 55010 + 16 + 3 && panel.at(217) == 55010 + 24);
    assert(panel.at(229) == 55103 && panel.at(230) == 55108 && panel.at(231) == 55111 && panel.at(232) == 55137);
    air.value = 65;
    panel.fahrenheit = true;
    panel.engine(data);
    panel.diagnostics(air, Sample());
    assert(panel.at(200) == 55501 && panel.at(201) == 55503 && panel.at(229) == 55125);
    panel.diagnostics(Sample(), gearbox);
    assert(panel.at(229) == 55110 && panel.at(214) == 55010);
}
