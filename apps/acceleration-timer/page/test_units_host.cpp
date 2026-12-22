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
#if defined STYLE_CLASSIC
    assert(screen.firstText() == 50 && screen.texts() == 22);
    assert(!strcmp(screen.text(Timer::speed_value), "62") && !strcmp(screen.text(Timer::speed_unit), "mph"));
#endif
    car.distance = 1;
    screen.units(units::resolve(units::imperial, car));
    screen.select(data, miles.ids);
    assert(!memcmp(miles.ids, automatic.ids, sizeof miles.ids));
#if defined STYLE_CLASSIC
    // at 100 km/h the pointer reaches the end of both launch scales
    assert(!strcmp(screen.text(Timer::interval), "0 - 60"));
#else
    assert(memcmp(miles.ids, km.ids, sizeof miles.ids));
#endif
    screen.units(units::resolve(units::automatic, car));
    screen.select(data, automatic.ids);
    assert(!memcmp(km.ids, automatic.ids, sizeof km.ids));
#if defined STYLE_CLASSIC
    assert(!strcmp(screen.text(Timer::speed_value), "100") && !strcmp(screen.text(Timer::speed_unit), "km/h"));
    screen.blank(automatic.ids);
    assert(!strcmp(screen.text(Timer::speed_value), "-") && !strcmp(screen.text(Timer::interval), "0 - 100"));
#endif
}
