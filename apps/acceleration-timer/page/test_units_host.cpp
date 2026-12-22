// SPDX-License-Identifier: GPL-3.0-only
// speed units and interval selection on the Acceleration page
#include "apps/acceleration-timer/page/runs.hpp"
#include <assert.h>

using namespace sport_page;

int main() {
    Runs screen;
    const SportData data = {0, 100, 0, 0, 0, SPORT_KMH};
    units::Car car = {2, 1, 1, 1, 1, true};
    Timer km, miles, automatic;
    screen.units(units::resolve(units::metric, car));
    screen.select(data, km.ids);
    assert(!screen.state().imperial);
    screen.units(units::resolve(units::automatic, car));
    screen.select(data, automatic.ids);
    assert(screen.state().imperial);
    car.distance = 1;
    screen.units(units::resolve(units::imperial, car));
    screen.select(data, miles.ids);
    assert(!memcmp(miles.ids, automatic.ids, sizeof miles.ids));
    assert(memcmp(miles.ids, km.ids, sizeof miles.ids));
    screen.units(units::resolve(units::automatic, car));
    screen.select(data, automatic.ids);
    assert(!memcmp(km.ids, automatic.ids, sizeof km.ids));
}
