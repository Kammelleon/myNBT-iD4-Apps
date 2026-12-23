// SPDX-License-Identifier: GPL-3.0-only
// temperature digits and warning levels in the selected units
#include "platform/sport-page/sport-page.hpp"
#include "apps/engine-temperatures/style.hpp"
#include <assert.h>

using namespace sport_page;

// the warm-up clock counts up while warming, survives a visit and a brief gap, and holds once ready
static void warmResume() {
    ThermalPanel warm(false);
    SportData pair = {0, 0, 0, 70, 70, SPORT_COOLANT | SPORT_OIL};
    warm.engine(pair, 1000);
    assert(warm.at(221) == 55199 && warm.at(224) == 55199);
    warm.engine(pair, 6000);
    assert(warm.at(221) == 55204 && warm.at(222) == 55199);
    warm.revisit();
    warm.engine(pair, 66000);
    assert(warm.at(221) == 55204 && warm.at(224) == 55200);
    SportData coolantOnly = {0, 0, 0, 70, 0, SPORT_COOLANT};
    warm.engine(coolantOnly, 70000);
    assert(warm.at(221) == 55208);
    warm.engine(coolantOnly, 80001);
    assert(warm.at(221) == 55209);
    SportData ready = {0, 0, 0, 90, 90, SPORT_COOLANT | SPORT_OIL};
    warm.engine(pair, 90000);
    warm.engine(ready, 120000);
    assert(warm.at(221) == 55199 && warm.at(222) == 55202 && warm.at(224) == 55199);
    warm.engine(ready, 200000);
    assert(warm.at(221) == 55199 && warm.at(222) == 55202 && warm.at(224) == 55199);
}

static void revisitBeforeReadings() {
    ThermalPanel warm(false);
    SportData pair = {0, 0, 0, 70, 70, SPORT_COOLANT | SPORT_OIL};
    warm.engine(pair, 1000);
    warm.engine(pair, 601000);
    assert(warm.warmElapsed(601000) == 600);
    warm.revisit();
    warm.engine(SportData(), 612000);
    assert(warm.at(221) == 55209);
    warm.revisit();
    warm.engine(pair, 632000);
    assert(warm.warmElapsed(632000) == 631);
    pair.coolant = pair.oil = 79;
    warm.engine(pair, 692000);
    assert(warm.warmElapsed(692000) == 691);
}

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
    warmResume();
    revisitBeforeReadings();
}
