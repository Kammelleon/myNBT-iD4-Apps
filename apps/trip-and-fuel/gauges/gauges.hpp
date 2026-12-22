// SPDX-License-Identifier: GPL-3.0-only
// select the Trip and Fuel scales, sector states and readings
#ifndef APPS_TRIP_AND_FUEL_GAUGES_GAUGES_HPP
#define APPS_TRIP_AND_FUEL_GAUGES_GAUGES_HPP
#include "apps/trip-and-fuel/readings.hpp"
#include <stdlib.h>

namespace trip {
namespace dial = sport_page::dial;
struct Models : Readings {
    void left(unsigned model, unsigned cells, int value, bool valid) {
        number(model, 55233, cells, value, valid);
        unsigned end = model;
        while (end+1 < model+cells && at(end+1) != 55244) ++end;
        while (model < end) {
            unsigned digit = at(model);
            at(model++) = at(end);
            at(end--) = digit;
        }
    }

    void temperature(unsigned model, const Value& sample, bool fahrenheit, bool cold) {
        const unsigned base = cold ? 55277 : 55255;
        const int value = fahrenheit ? fahrenheit10(sample.value) : sample.value;
        number(model, base, 3, value / 10, sample.stamp);
        if (sample.stamp && value < 0 && value > -10) at(model+1) = base+10;
        at(model+3) = base + (sample.stamp ? 12 + abs(value)%10 : 11);
    }

    void now(const Values& v, const SportData& data, const units::Choice& u) {
        const int rate = v.counter.tenths(data);
        const bool moving = (data.valid & SPORT_KMH) && data.kmh >= 5;
        const int unit = consumption_unit(u);
        const int mean = economy(v.consumption10.value, v.consumption10.unit, per_100km);
        const bool compare = moving && rate >= 0 && v.consumption10.stamp && mean >= 0;
        const unsigned lit = level(rate, 200, dial::count);
        blades(33, 55004, dial::sectors, lit);
        at(47) = moving ? 55116 + u.consumption : 55120 + (gallons(u) ? int(u.consumption) : 0);
        at(48) = compare ? 55124 + level(mean, 200, dial::count) : 55123;
        const int value = moving ? economy(rate, per_100km, unit) : volume(rate, u);
        centered(51, 55179, 4, value < 10 ? 10 + value : value, rate >= 0);  // the 1 becomes a 0
        if (rate < 0) return;
        if (value < 10) at(52) = 55179;
        at(value < 100 ? 53 : value < 1000 ? 57 : 54) += 12;
    }

    Models(const Values& v, const SportData& data, const units::Choice& u) {
        at(31) = 55000 + u.miles;
        at(32) = 55002 + u.fahrenheit;
        now(v, data, u);
        tank(v.tank, u, 63, 55221, 55299, 41, 55068);
        at(49) = 55173 + u.consumption;
        at(50) = 55177 + (v.reserve.stamp && v.reserve.value);
        number(58, 55201, 4, u.miles ? miles(v.range.value) : v.range.value, v.range.stamp, 62);
        if (u.miles) at(62) += 4;
        const int mean = economy(v.consumption10.value, v.consumption10.unit, consumption_unit(u));
        const int capped = mean > 999 ? 999 : mean;
        left(65, 3, capped/10, v.consumption10.stamp);
        if (v.consumption10.stamp) at(capped < 100 ? 66 : 67) = 55245 + capped%10;
        left(68, 3, average_whole(v.kmh10.value, v.kmh10.unit, u.miles), v.kmh10.stamp);
        const int km = v.distance.km();
        left(71, 6, u.miles ? miles(km) : km, v.distance.known());
        temperature(77, v.exterior10, u.fahrenheit, cold(v.exterior10));
        number(81, 55255, 3, v.percent.value, v.percent.stamp);
        temperature(84, v.interior10, u.fahrenheit, false);
    }

    static int fahrenheit10(int tenths) { return units::scaled(tenths, 9, 5) + 320; }
    static int miles(int km) { return int((km * 15625LL + 12573) / 25146); }
};
}
#endif
