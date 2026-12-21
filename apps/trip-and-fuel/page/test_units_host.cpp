// SPDX-License-Identifier: GPL-3.0-only
// Trip and Fuel in other units: metric CDS readings converted, iDrive's averages taken in the unit they come in
#include "apps/trip-and-fuel/page/trip.hpp"
#include <assert.h>

using namespace trip;

static Values readings(const char* consumption, const char* speed) {
    Values v = Values();
    v.deliver(fuel, "{\"fuel\":{\"range\":833,\"tanklevel\":46,\"reserve\":0}}", 100);
    v.deliver(average, consumption, 100);
    v.deliver(trip::speed, speed, 100);
    v.deliver(outside, "{\"temperatureExterior\":2.5}", 100);
    v.deliver(cabin, "{\"temperatureInterior\":21.5}", 100);
    return v;
}

static void american() {
    const units::Choice us = {true, true, true, true, units::mpg_us};
    const Values v = readings("{\"averageConsumption\":{\"averageConsumption2\":10.8,\"unit\":1}}",
                              "{\"averageSpeed\":{\"averageSpeed2\":63.5,\"unit\":1}}");
    Models m(v, SportData(), us);
    assert(m.at(31) == 55001 && m.at(32) == 55003 && m.at(49) == 55175 && m.at(47) == 55122);
    assert(m.at(62) == 55219);
    // 46 l is 12 US gallons, 833 km 518 miles, 10.8 l/100 km 21.8 mpg, 63.5 km/h 39 mph
    assert(m.at(63) == 55223 && m.at(64) == 55222);
    assert(m.at(58) == 55206 && m.at(59) == 55202 && m.at(60) == 55209 && m.at(61) == 55212);
    assert(m.at(65) == 55235 && m.at(66) == 55234 && m.at(67) == 55253);
    assert(m.at(68) == 55236 && m.at(69) == 55242 && m.at(70) == 55244);
    // 2.5 C is 36.5 F, still shown as cold; 21.5 C is 70.7 F
    assert(m.at(77) == 55283 && m.at(78) == 55280 && m.at(79) == 55288 && m.at(80) == 55294);
    assert(m.at(84) == 55255 && m.at(85) == 55262 && m.at(87) == 55274);
}

static void reportedInOtherUnits() {
    const Values v = readings("{\"averageConsumption\":{\"averageConsumption2\":27.4,\"unit\":3}}",
                              "{\"averageSpeed\":{\"averageSpeed2\":40,\"unit\":2}}");
    Models metric(v, SportData(), units::metric_units());
    // 27.4 mpg US is 8.6 l/100 km and 40 mph is 64 km/h
    assert(metric.at(65) == 55241 && metric.at(66) == 55251 && metric.at(49) == 55173);
    assert(metric.at(68) == 55239 && metric.at(69) == 55237 && metric.at(31) == 55000);
    units::Choice same = units::metric_units();
    same.miles = true;
    same.consumption = units::mpg_us;
    Models shown(v, SportData(), same);
    assert(shown.at(65) == 55235 && shown.at(66) == 55240 && shown.at(67) == 55249);
    assert(shown.at(68) == 55237 && shown.at(69) == 55233 && shown.at(32) == 55002);
    // British gallons are larger: 27.4 mpg US is 32.9 mpg UK
    same.consumption = units::mpg_uk;
    Models british(v, SportData(), same);
    assert(british.at(65) == 55236 && british.at(66) == 55235 && british.at(67) == 55254);
    assert(british.at(49) == 55174 && british.at(47) == 55121);
    // 46 l is 10 British gallons
    assert(british.at(63) == 55221 && british.at(64) == 55222);
}

static void scales() {
    Values v = Values();
    v.counter.push("{\"consumption\":0}", 1000);
    v.counter.push("{\"consumption\":0}", 2000);
    v.counter.push("{\"consumption\":0}", 3000);
    SportData d = {0, 5, 0, 0, 0, SPORT_KMH};
    units::Choice u = units::metric_units();
    u.fahrenheit = true;
    v.exterior10.stamp = 1;
    v.exterior10.value = 30;
    Models metric(v, d, u);
    assert(metric.at(47) == 55116 && metric.at(52) == 55179 && metric.at(53) == 55191);
    assert(metric.at(77) == 55284 && metric.at(80) == 55293);
    v.exterior10.value = 31;
    for (int i = 1; i < 4; ++i) {
        u.consumption = units::Consumption(i);
        Models inverse(v, d, u);
        assert(inverse.at(47) == unsigned(55116+i) && inverse.at(49) == unsigned(55173+i));
        assert(inverse.at(51) == 55188 && inverse.at(54) == 55200);
        assert(inverse.at(77) == 55262 && inverse.at(80) == 55273);
    }
}

// less than a litre an hour keeps its digit after the point
static void idling() {
    Values v = Values();
    v.counter.push("{\"consumption\":0}", 1000);
    v.counter.push("{\"consumption\":222}", 2000);
    v.counter.push("{\"consumption\":444}", 3000);
    SportData d = {0, 0, 0, 0, 0, SPORT_KMH};
    Models m(v, d, units::metric_units());
    assert(v.counter.tenths(d) == 8 && m.at(47) == 55120);
    assert(m.at(52) == 55179 && m.at(53) == 55199);
}

static void conversions() {
    assert(economy(0, per_100km, mpg_us) == max_tenths && economy(0, mpg_us, per_100km) == 0);
    assert(economy(0, mpg_us, mpg_uk) == 0 && economy(0, km_per_litre, mpg_us) == 0);
    assert(economy(100, per_100km, km_per_litre) == 100 && economy(-1, per_100km, mpg_uk) == -1);
    assert(volume(46, units::metric_units()) == 46 && average_speed(1000, 1, true) == 621);
    assert(average_whole(635, 1, true) == 39 && average_whole(395, 2, false) == 64);
    assert(average_whole(635, 1, false) == 64);
}

static void tankWarning() {
    Values v = Values();
    units::Choice u = units::metric_units();
    Models missing(v, SportData(), u);
    assert(missing.at(63) == 55231 && missing.at(64) == 55232);
    v.tank.stamp = 1;
    Models empty(v, SportData(), u);
    assert(empty.at(63) == 55299 && empty.at(64) == 55310);
    v.tank.value = 10;
    Models low(v, SportData(), u);
    assert(low.at(63) == 55299 && low.at(64) == 55300);
    u.consumption = units::mpg_us;
    Models red(v, SportData(), u);
    assert(red.at(63) == 55302 && red.at(64) == 55310);
    v.tank.value = 11;
    Models white(v, SportData(), u);
    assert(white.at(63) == 55224 && white.at(64) == 55232);
}

int main() {
    tankWarning();
    scales();
    idling();
    american();
    reportedInOtherUnits();
    conversions();
    puts("Trip and Fuel units passed");
}
