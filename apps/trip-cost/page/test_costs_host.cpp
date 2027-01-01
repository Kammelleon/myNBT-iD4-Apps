// SPDX-License-Identifier: GPL-3.0-only
// amounts from known readings, and none from readings that are missing
#include "apps/trip-cost/page/costs.hpp"
#include <assert.h>

using namespace cost;

static const units::Choice metric = units::metric_units();

// 312 km at 6.4 l/100 km, 5.8 l/100 km now at 96 km/h and 33 of 57 litres in the tank
static Values drive() {
    Values v = Values();
    v.deliver(average, "{\"averageConsumption\":{\"averageConsumption2\":6.4,\"unit\":1}}", 3000);
    v.deliver(fuel, "{\"fuel\":{\"range\":500,\"tanklevel\":33,\"reserve\":0}}", 3000);
    v.deliver(consumption, "{\"consumption\":65000}", 1000);
    v.deliver(consumption, "{\"consumption\":1010}", 2000);
    v.deliver(consumption, "{\"consumption\":2556}", 3000);
    v.full = 57;
    char line[40];
    const int size = format(line, sizeof line, 1000, 312);
    const int fd = open("cost-record", O_WRONLY | O_CREAT | O_TRUNC, 0644);
    assert(fd >= 0 && write(fd, line, size) == size && !close(fd));
    v.distance.poll(1000, "cost-record");
    unlink("cost-record");
    return v;
}

static SportData speed(int kmh) {
    SportData data = SportData();
    data.valid = SPORT_KMH;
    data.kmh = kmh;
    return data;
}

static void amounts() {
    const Values v = drive();
    const Costs c(v, speed(96), 145, metric);
    assert(c.trip == 2895 && c.average10 == 93 && c.distance == 312 && c.used10 == 200 && c.fill == 3480);
    assert(c.now10 == 84 && c.hour == 807);
    const Costs slow(v, speed(4), 145, metric), blind(v, SportData(), 145, metric);
    assert(slow.now10 == -1 && slow.hour == 807 && blind.now10 == -1 && blind.hour == 807);
}

static void unknown() {
    Values v = drive();
    const Costs free(v, speed(96), 0, metric);
    assert(free.trip == -1 && free.now10 == -1 && free.hour == -1 && free.average10 == -1 && free.fill == -1);
    assert(free.distance == 312 && free.used10 == 200);
    v.full = 0;
    assert(Costs(v, speed(96), 145, metric).fill == -1);
    v.full = 30;
    assert(!Costs(v, speed(96), 145, metric).fill);
    v.expire(7999);
    assert(v.level.stamp && v.economy.stamp && !v.counter.count);
    v.expire(8000);
    const Costs old(v, speed(96), 145, metric);
    assert(old.trip == -1 && old.average10 == -1 && old.fill == -1 && old.hour == -1 && old.distance == 312);
    const Costs none(Values(), SportData(), 145, metric);
    assert(none.trip == -1 && none.distance == -1 && none.used10 == -1);
}

// the car gives the average in the unit set in iDrive
static void otherUnits() {
    Values v = drive();
    const char* const same[] = {
        "{\"averageConsumption\":{\"averageConsumption2\":44.1,\"unit\":2}}",
        "{\"averageConsumption\":{\"averageConsumption2\":36.8,\"unit\":3}}",
        "{\"averageConsumption\":{\"averageConsumption2\":15.6,\"unit\":4}}"
    };
    for (unsigned i = 0; i < 3; ++i) {
        v.deliver(average, same[i], 3000);
        const int trip = Costs(v, speed(96), 145, metric).trip;
        assert(trip >= 2880 && trip <= 2910);
    }
    v.deliver(average, "{\"averageConsumption\":{\"averageConsumption2\":0,\"unit\":3}}", 3000);
    assert(Costs(v, speed(96), 145, metric).trip == -1);
    v.deliver(average, "{\"averageConsumption\":{\"averageConsumption2\":0,\"unit\":1}}", 3000);
    assert(!Costs(v, speed(96), 145, metric).trip);
    // per 100 miles, in miles and gallons; the price stays the price of a litre
    const units::Choice us = units::resolve(units::imperial, units::Car());
    const Costs c(drive(), speed(96), 145, us);
    assert(c.trip == 2895 && c.distance == 194 && c.used10 == 53 && c.average10 == 149 && c.now10 == 135);
    assert(c.hour == 807 && c.fill == 3480);
}

int main() {
    amounts();
    unknown();
    otherUnits();
    puts("Trip costs passed");
}
