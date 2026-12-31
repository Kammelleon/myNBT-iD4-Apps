// SPDX-License-Identifier: GPL-3.0-only
// M Gauges for a manual gearbox: charge air on the third dial
#define MANUAL_GEARBOX
#include "apps/engine-temperatures/gauges/gauges.hpp"
#include <assert.h>

using namespace sport_page;

int main() {
    ThermalPanel panel(false);
    assert(panel.start == 200 && panel.count == 40);
    const SportData data = {0, 0, 0, 96, 108, SPORT_COOLANT | SPORT_OIL};
    Sample air = {1000, 38}, gearbox = {1000, 84};
    panel.engine(data);
    panel.diagnostics(air, gearbox);
    assert(panel.at(200) == 55500 && panel.at(201) == 55502 && panel.at(204) == 55025);
    assert(panel.at(233) == 55087 && panel.at(234) == 55092 && panel.at(235) == 55170);
    assert(panel.at(216) == 55004 + 16 + 3 && panel.at(217) == 55004 + 24);
    air.value = 65;
    panel.fahrenheit = true;
    panel.engine(data);
    panel.diagnostics(air, Sample());
    assert(panel.at(200) == 55501 && panel.at(201) == 55503 && panel.at(230) == 55097 && panel.at(231) == 55100);
    panel.diagnostics(Sample(), gearbox);
    assert(panel.at(231) == 55094 && panel.at(214) == 55004 && panel.at(235) == 55170);
}
