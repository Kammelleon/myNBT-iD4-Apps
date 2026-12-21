// SPDX-License-Identifier: GPL-3.0-only
// select Trip and Fuel digits, scale labels and lit blades
#ifndef APPS_TRIP_AND_FUEL_BARS_BARS_HPP
#define APPS_TRIP_AND_FUEL_BARS_BARS_HPP
#include "apps/trip-and-fuel/page/page.hpp"
#include "platform/sport-page/dial.hpp"
#include "platform/sport-page/images.hpp"

namespace trip {
struct Models : sport_page::ImageSet<31, 87> {
    enum { size = 87 - start + 1 };

    void bar(unsigned model, unsigned base, unsigned sectors, unsigned lit) {
        for (unsigned i = 0; i < sectors; ++i) at(model+i) = sport_page::dial::image(base, i, lit);
    }

    void left(unsigned model, unsigned base, unsigned cells, int value, bool valid, unsigned unit) {
        number(model, base, cells, value, valid, model+cells);
        at(model+cells) += unit - (base+12);
    }

    void decimal(unsigned model, unsigned base, int value, bool valid) {
        number(model, base, 3, value/10, valid);
        if (valid && value < 0 && value > -10) at(model+1) = base+10;
        at(model+3) = base+12 + (valid ? (value < 0 ? -value : value) % 10 : 10);
    }

    void now(const Values& v, const SportData& data, const units::Choice& u) {
        const int rate = v.counter.tenths(data);
        const bool moving = (data.valid & SPORT_KMH) && data.kmh >= 5;
        const int shown = moving ? economy(rate, per_100km, consumption_unit(u)) : volume(rate, u);
        decimal(48, 55170, shown, rate >= 0);
        at(52) = moving ? 55193 + u.consumption : 55197 + (gallons(u) ? u.consumption : 0);
        const unsigned lit = level(rate, 200, sport_page::dial::count);
        bar(53, 55060, sport_page::dial::sectors, lit);
        const int mean = economy(v.consumption10.value, v.consumption10.unit, per_100km);
        const unsigned mark = level(mean, 200, sport_page::dial::count);
        at(87) = moving && v.consumption10.stamp && mark < lit ? 55307 + mark : 55306;
    }

    void averages(const Values& v, const units::Choice& u) {
        const int mean = economy(v.consumption10.value, v.consumption10.unit, consumption_unit(u));
        const int shown = mean > 999 ? 999 : mean;
        const bool valid = v.consumption10.stamp != 0;
        number(61, 55200, 2, shown/10, valid, 63);
        const unsigned unit = gallons(u) ? 1 : u.consumption == units::km_per_litre ? 2 : 0;
        at(63) = 55233 + 3*unit + (valid ? 1 + (shown >= 100) : 0);
        at(64) = valid ? 55212 + 10*(shown >= 100) + shown%10 : 55232;
        left(65, 55200, 3, average_whole(v.kmh10.value, v.kmh10.unit, u.miles), v.kmh10.stamp, 55242 + 3*u.miles);
    }

    static int temperature(int tenths, bool fahrenheit) {
        return fahrenheit ? units::fahrenheit_change(tenths) + 320 : tenths;
    }

    static int distance_units(int km, bool miles) {
        return miles ? units::scaled(km, 15625, 25146) : km;
    }

    Models(const Values& v, const SportData& data, const units::Choice& u) {
        at(31) = 55000;
        at(32) = 55001 + u.fahrenheit;
        left(33, 55130, 4, distance_units(v.range.value, u.miles), v.range.stamp, 55142 + 4*u.miles);
        const bool low = v.tank.stamp && v.tank.value <= 10;
        number(38, low ? 55356 : 55150, 2, volume(v.tank.value, u), v.tank.stamp);
        at(40) = 55162 + (gallons(u) ? u.consumption : 0);
        at(41) = 55165 + (v.reserve.stamp && v.reserve.value);
        bar(42, 55010, 6, level(v.tank.value, 80, 6*sport_page::dial::blades));
        now(v, data, u);
        averages(v, u);
        const int km = v.distance.km();
        left(69, 55200, 6, distance_units(km, u.miles), v.distance.known(), 55248 + 6*u.miles);
        const bool cold = v.exterior10.stamp && v.exterior10.value <= 30;
        decimal(76, cold ? 55283 : 55260, temperature(v.exterior10.value, u.fahrenheit), v.exterior10.stamp);
        number(80, 55260, 3, v.percent.value, v.percent.stamp);
        decimal(83, 55260, temperature(v.interior10.value, u.fahrenheit), v.interior10.stamp);
    }
};
}
#endif
