// SPDX-License-Identifier: GPL-3.0-only
// two gauges and three rows; every scale runs evenly in the unit it shows
#ifndef APPS_TRIP_AND_FUEL_CLASSIC_CLASSIC_HPP
#define APPS_TRIP_AND_FUEL_CLASSIC_CLASSIC_HPP
#include "apps/trip-and-fuel/page/page.hpp"
#include "platform/sport-page/classic.hpp"

namespace trip {
struct Models : sport_page::ClassicSet<31, 50, 26> {
    enum { size = count, steps = sport_page::dial::count };
    enum Word { rate_scale, fuel_scale = 5, rate_value = 10, fuel_value, rate_unit, fuel_unit, rate_name, fuel_name,
                names, values = names + 3, row_units = values + 3, low_fuel = row_units + 3 };

    void scale(unsigned first, int step) {
        for (int i = 0; i < 5; ++i) whole(first + i, i * step, true);
    }

    void now(const Values& v, const SportData& data, const units::Choice& u) {
        const int rate = v.counter.tenths(data);
        const bool moving = (data.valid & SPORT_KMH) && data.kmh >= 5;
        const int unit = consumption_unit(u);
        const int shown = moving ? economy(rate, per_100km, unit) : volume(rate, u);
        const int step = !moving ? (gallons(u) ? 1 : 5) : unit == mpg_uk ? 20 : unit == mpg_us ? 15 : 5;
        static const char* const units_moving[] = {"l/100 km", "mpg", "mpg", "km/l"};
        gauge(33, 55001, level(shown, step * 40, steps), rate >= 0);
        scale(rate_scale, step);
        // hardly any fuel used: no room for tenths between the scale's numbers
        if (shown < 1000) fraction(rate_value, shown, rate >= 0, 1);
        else whole(rate_value, shown / 10, true);
        word(rate_unit, moving ? units_moving[u.consumption] : gallons(u) ? "gal/h" : "l/h");
        word(rate_name, "Consumption");
    }

    void tank(const Value& litres, const units::Choice& u) {
        const bool low = litres.stamp && litres.value <= 10;
        const int step = gallons(u) ? 5 : 20, shown = volume(litres.value, u);
        gauge(41, 55001, level(shown, step * 4, steps), litres.stamp != 0);
        scale(fuel_scale, step);
        whole(fuel_value, shown, litres.stamp != 0);
        whole(low_fuel, shown, true);
        word(low ? fuel_value : low_fuel, "");
        word(fuel_unit, gallons(u) ? "gal" : "l");
        word(fuel_name, "Fuel");
    }

    Models(const Values& v, const SportData& data, const units::Choice& u) {
        at(31) = at(32) = 55000;
        at(49) = at(50) = 63533;
        now(v, data, u);
        tank(v.tank, u);
        word(names, "Range");
        word(names + 1, "Average");
        word(names + 2, "Trip");
        whole(values, u.miles ? miles(v.range.value) : v.range.value, v.range.stamp != 0);
        const int mean = economy(v.consumption10.value, v.consumption10.unit, consumption_unit(u));
        fraction(values + 1, mean > 999 ? 999 : mean, v.consumption10.stamp != 0, 1);
        const int km = v.distance.km();
        whole(values + 2, u.miles ? miles(km) : km, v.distance.known());
        static const char* const average_units[] = {"l/100", "mpg", "mpg", "km/l"};
        word(row_units, u.miles ? "mi" : "km");
        word(row_units + 1, average_units[u.consumption]);
        word(row_units + 2, u.miles ? "mi" : "km");
    }

    static int miles(int km) { return int((km * 15625LL + 12573) / 25146); }
};
}
#endif
