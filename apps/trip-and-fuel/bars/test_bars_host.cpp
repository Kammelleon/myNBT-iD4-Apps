// SPDX-License-Identifier: GPL-3.0-only
// readings, unit changes and expiry on both Trip and Fuel bars
#include "apps/trip-and-fuel/bars/bars.hpp"
#include <assert.h>

using namespace trip;

static Values sample() {
    Values v = Values();
    v.deliver(fuel, "{\"fuel\":{\"range\":426,\"tanklevel\":46,\"reserve\":0}}", 100);
    v.deliver(average, "{\"averageConsumption\":{\"averageConsumption2\":10.8,\"unit\":1}}", 100);
    v.deliver(speed, "{\"averageSpeed\":{\"averageSpeed2\":63.5,\"unit\":1}}", 100);
    v.deliver(outside, "{\"temperatureExterior\":2.5}", 100);
    v.deliver(battery, "{\"battery\":82}", 100);
    v.deliver(cabin, "{\"temperatureInterior\":21.5}", 100);
    v.deliver(consumption, "{\"consumption\":0}", 100);
    v.deliver(consumption, "{\"consumption\":2611}", 1100);
    v.deliver(consumption, "{\"consumption\":5222}", 2100);
    FILE* file = fopen("trip-sample", "w");
    assert(file && fprintf(file, "T1 100 4134\n") > 0 && !fclose(file));
    v.distance.poll(100, "trip-sample");
    unlink("trip-sample");
    return v;
}

static void metric(const Values& v, SportData data) {
    Models m(v, data, units::resolve(units::metric, units::Car()));
    assert(m.at(33) == 55134 && m.at(34) == 55132 && m.at(35) == 55136 && m.at(37) == 55144);
    assert(m.at(38) == 55156 && m.at(39) == 55154 && m.at(45) == 55037);
    assert(m.at(48) == 55179 && m.at(51) == 55186 && m.at(52) == 55193 && m.at(56) == 55089);
    assert(m.at(61) == 55201 && m.at(62) == 55200 && m.at(63) == 55235 && m.at(64) == 55230);
    assert(m.at(65) == 55206 && m.at(66) == 55204 && m.at(68) == 55243 && m.at(75) == 55251);
    assert(m.at(76) == 55285 && m.at(79) == 55300 && m.at(80) == 55262 && m.at(86) == 55277);
    assert(m.at(87) == 55306);
    data.kmh = 50;
    Models above(v, data, units::metric_units());
    assert(above.at(87) == 55333 && above.at(60) == 55119);
}

static void mixed(const Values& v, SportData data) {
    units::Choice u = units::resolve(units::imperial, units::Car());
    Models us(v, data, u);
    assert(us.at(32) == 55002 && us.at(37) == 55148 && us.at(40) == 55164 && us.at(38) == 55152);
    assert(us.at(52) == 55195 && us.at(63) == 55238 && us.at(64) == 55230 && us.at(68) == 55246);
    assert(us.at(76) == 55289 && us.at(77) == 55286 && us.at(79) == 55300 && us.at(86) == 55279);
    data.kmh = 0;
    Models idle(v, data, u);
    assert(idle.at(52) == 55199 && idle.at(48) == 55172 && idle.at(51) == 55187);
    const units::Car car = {2, 2, 2, 1, 1, true};
    u = units::resolve(units::automatic, car);
    Models uk(v, data, u);
    assert(uk.at(40) == 55163 && uk.at(38) == 55150 && uk.at(52) == 55198);
    u.consumption = units::km_per_litre;
    data.kmh = 100;
    Models mixed(v, data, u);
    assert(mixed.at(40) == 55162 && mixed.at(52) == 55196 && mixed.at(63) == 55240 && mixed.at(75) == 55257);
}

int main() {
    SportData data = SportData();
    data.valid = SPORT_KMH;
    data.kmh = 100;
    Values v = sample();
    metric(v, data);
    mixed(v, data);
    v.deliver(fuel, "{\"fuel\":{\"range\":12,\"tanklevel\":10,\"reserve\":1}}", 100);
    v.deliver(outside, "{\"temperatureExterior\":-0.1}", 100);
    Models low(v, data, units::metric_units());
    assert(low.at(38) == 55356 && low.at(41) == 55166 && low.at(77) == 55293 && low.at(79) == 55296);
    v.expire(5100);
    v.distance = Distance();
    Models empty(Values(), SportData(), units::metric_units());
    Models expired(v, SportData(), units::metric_units());
    assert(!memcmp(expired.ids, empty.ids, sizeof empty.ids));
}
