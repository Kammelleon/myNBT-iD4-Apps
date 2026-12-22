// SPDX-License-Identifier: GPL-3.0-only
// temperature digits and warning levels in the selected units
#include "platform/sport-page/sport-page.hpp"
#include "apps/engine-temperatures/style.hpp"
#include <assert.h>

using namespace sport_page;

int main() {
    const units::Car car = {1, 1, 2, 1, 1, true};
    ThermalPanel panel(units::resolve(units::metric, car).fahrenheit);
    SportData data = {0, 0, 0, 78, 79, SPORT_COOLANT | SPORT_OIL};
    panel.engine(data, 1000);
    assert(panel.at(200) == 55000 && panel.at(235) == 55228 && panel.at(220) == 55042);
    Sample gearbox = {1000, 50};
    panel.gearboxRate(gearbox);
    gearbox.stamp = 31000;
    gearbox.value = 52;
    panel.gearboxRate(gearbox);
    panel.diagnostics(Sample(), gearbox);
    assert(panel.at(228) == 55216 && panel.at(230) == 55212 && panel.at(231) == 55226);
    panel.fahrenheit = units::resolve(units::imperial, units::Car()).fahrenheit;
    panel.diagnostics(Sample(), gearbox);
    assert(panel.at(228) == 55219 && panel.at(230) == 55214 && panel.at(231) == 55354);
    panel.fahrenheit = units::resolve(units::automatic, car).fahrenheit;
    data.coolant = 79;
    panel.engine(data, 32000);
    assert(panel.at(200) == 55352 && panel.at(235) == 55353 && panel.at(220) == 55043);
    assert(panel.at(221) == 55200 && panel.at(222) == 55202);
    panel.reset();
    panel.engine(data, 33000);
    panel.diagnostics(Sample(), gearbox);
    assert(panel.at(221) == 55209 && panel.at(231) == 55227);
}
