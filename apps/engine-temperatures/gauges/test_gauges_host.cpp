// SPDX-License-Identifier: GPL-3.0-only
// temperature digits and warning levels in the selected units
#include "platform/sport-page/sport-page.hpp"
#include "apps/engine-temperatures/style.hpp"
#include <assert.h>

using namespace sport_page;

int main() {
    const units::Car car = {1, 1, 1, 1, 1, true};
    ThermalPanel panel(units::resolve(units::metric, car).fahrenheit);
    const unsigned* ids = panel.ids;
    assert(panel.start == 200 && panel.count == 46);
    SportData data = {0, 0, 0, 96, 108, SPORT_COOLANT | SPORT_OIL};
    panel.engine(data);
    assert(ids[23] == 55093 && ids[24] == 55090 && ids[4] == 55025 && ids[5] == 55028);
    assert(ids[25] == 55085 && ids[26] == 55084 && ids[27] == 55092 && ids[11] == 55030);
    Sample air = {1000, 38}, gearbox = {1000, 84};
    panel.diagnostics(air, gearbox);
    assert(ids[33] == 55092 && ids[34] == 55088 && ids[16] == 55021);
    assert(ids[39] == 55128 && ids[40] == 55123 && ids[42] == 55152 && ids[36] == 55064);
    panel.fahrenheit = units::resolve(units::imperial, car).fahrenheit;
    panel.engine(data);
    assert(ids[0] == 55001 && ids[1] == 55003);
    assert(ids[20] == 55086 && ids[21] == 55084 && ids[22] == 55089 && ids[4] == 55025);
    assert(ids[25] == 55086 && ids[26] == 55086 && ids[27] == 55090 && ids[45] == 55170);
    data.coolant = -40;
    panel.engine(data);
    assert(ids[20] == 55118 && ids[21] == 55112 && ids[22] == 55108);
    panel.fahrenheit = units::resolve(units::automatic, car).fahrenheit;
    data.coolant = 118;
    data.oil = 151;
    gearbox.value = 121;
    panel.engine(data);
    panel.diagnostics(air, gearbox);
    assert(ids[0] == 55000 && ids[1] == 55002);
    assert(ids[20] == 55097 && ids[25] == 55097 && ids[30] == 55097 && ids[45] == 55171);
}
