// SPDX-License-Identifier: GPL-3.0-only
// Basic for a manual gearbox: charge air in the third row, the warm-up time and the engine beside the rows
#define MANUAL_GEARBOX
#include "apps/engine-temperatures/basic/basic.hpp"
#include <assert.h>

using namespace sport_page;

int main() {
    ThermalPanel panel(false);
    assert(panel.start == 200 && panel.count == 30);
    const SportData pair = {0, 0, 0, 70, 70, SPORT_COOLANT | SPORT_OIL}, ready = {0, 0, 0, 96, 108, pair.valid};
    Sample air = {66000, 38}, gearbox = {66000, 84};
    panel.engine(pair, 1000);
    panel.engine(ready, 66000);
    panel.diagnostics(air, gearbox);
    assert(panel.at(200) == 55500 && panel.at(225) == 55502 && panel.at(205) == 55064);
    assert(panel.at(211) == 55009 && panel.at(212) == 55004 && panel.at(214) == 55037);
    assert(panel.at(215) == 55127 + 17 && panel.at(224) == 55311 + 17);
    assert(panel.at(216) == 55043 && panel.at(217) == 55204 && panel.at(219) == 55211 && panel.at(220) == 55200);
    air.value = 65;
    panel.fahrenheit = true;
    panel.engine(ready, 66000);
    panel.diagnostics(air, Sample());
    assert(panel.at(214) == 55040 && panel.at(215) == 55127 + 29 && panel.at(200) == 55501 && panel.at(225) == 55503);
    panel.diagnostics(Sample(), gearbox);
    assert(panel.at(211) == 55011 && panel.at(214) == 55037 && panel.at(215) == 55127 && panel.at(224) == 55311);
}
