// SPDX-License-Identifier: GPL-3.0-only
// words, scales and pointers of the Classic page in every unit, standing, driving and without data
#include "apps/trip-and-fuel/classic/classic.hpp"
#include <assert.h>

using namespace trip;

static void reads(const Models& m, unsigned first, const char* const* texts, unsigned count) {
    for (unsigned i = 0; i < count; ++i) {
        if (strcmp(m.texts[first + i], texts[i])) printf("%u: %s, not %s\n", first + i, m.texts[first + i], texts[i]);
        assert(!strcmp(m.texts[first + i], texts[i]));
    }
}

static Values readings(int litres, unsigned per_second) {
    Values v = Values();
    char text[80];
    snprintf(text, sizeof text, "{\"fuel\":{\"range\":426,\"tanklevel\":%d,\"reserve\":0}}", litres);
    v.deliver(fuel, text, 100);
    v.deliver(average, "{\"averageConsumption\":{\"averageConsumption2\":10.8,\"unit\":1}}", 100);
    for (unsigned i = 0; i < 4; ++i) {
        snprintf(text, sizeof text, "{\"consumption\":%u}", i * per_second);
        v.deliver(consumption, text, 1000 * (i + 1));
    }
    return v;
}

static SportData driving(int kmh) {
    SportData data = SportData();
    data.valid = SPORT_KMH;
    data.kmh = kmh;
    return data;
}

static void metric() {
    // 2000 counts a second are 7.2 l/h, at 100 km/h 7.2 l/100 km
    const Values v = readings(46, 2000);
    const Models moving(v, driving(100), units::metric_units()), standing(v, driving(0), units::metric_units());
    const char* const texts[] = {"0", "5", "10", "15", "20", "0", "20", "40", "60", "80", "7.2", "46", "l/100 km", "l",
        "Consumption", "Fuel", "Range", "Average", "Trip", "426", "10.8", "-", "km", "l/100", "km", ""};
    reads(moving, 0, texts, Models::words);
    // 7.2 of 20 lights 17 of 48 steps and 46 of 80 litres 28
    assert(moving.ids[2 + 2] == 55001 + 2 * 8 + 5 && moving.ids[2 + 3] == 55001 + 3 * 8);
    assert(moving.ids[10 + 4] == 55001 + 4 * 8 + 4 && moving.ids[10 + 5] == 55001 + 5 * 8);
    const char* const flow[] = {"l/h"};
    reads(standing, Models::rate_unit, flow, 1);
}

static void imperial() {
    const units::Choice us = units::resolve(units::imperial, units::Car());
    const Values v = readings(10, 2000);
    const Models moving(v, driving(100), us), standing(v, driving(0), us);
    // 7.2 l/100 km are 32.7 mpg and 10 litres, already little, 3 gallons
    const char* const texts[] = {"0", "15", "30", "45", "60", "0", "5", "10", "15", "20", "32.7", "", "mpg", "gal",
        "Consumption", "Fuel", "Range", "Average", "Trip", "265", "21.8", "-", "mi", "mpg", "mi", "3"};
    reads(moving, 0, texts, Models::words);
    const char* const flow[] = {"0", "1", "2", "3", "4"}, *const unit[] = {"gal/h"};
    reads(standing, 0, flow, 5);
    reads(standing, Models::rate_unit, unit, 1);
    // coasting: the pointer at the end and no tenths
    const Models coasting(readings(46, 0), driving(100), us);
    const char* const most[] = {"999"};
    reads(coasting, Models::rate_value, most, 1);
    assert(coasting.ids[2 + 7] == 55001 + 7 * 8 + 6);
}

// a car set to gallons of the UK or to km/l
static void chosenInTheCar() {
    const Values v = readings(46, 2000);
    units::Choice car = units::metric_units();
    car.consumption = units::mpg_uk;
    const char* const uk[] = {"0", "20", "40", "60", "80", "0", "5", "10", "15", "20", "39.2", "10", "mpg", "gal"};
    reads(Models(v, driving(100), car), 0, uk, 14);
    car.consumption = units::km_per_litre;
    const char* const km[] = {"0", "5", "10", "15", "20", "0", "20", "40", "60", "80", "13.9", "46", "km/l", "l"};
    reads(Models(v, driving(100), car), 0, km, 14);
}

static void missing() {
    const Models m(Values(), SportData(), units::metric_units());
    const char* const dash[] = {"-", "-"}, *const rows[] = {"-", "-", "-"}, *const none[] = {""};
    reads(m, Models::rate_value, dash, 2);
    reads(m, Models::values, rows, 3);
    reads(m, Models::low_fuel, none, 1);
    for (unsigned i = 0; i < 16; ++i) assert(m.ids[2 + i] == 55001 + i % 8 * 8);
}

int main() {
    metric();
    imperial();
    chosenInTheCar();
    missing();
    puts("Classic Trip and Fuel passed");
}
