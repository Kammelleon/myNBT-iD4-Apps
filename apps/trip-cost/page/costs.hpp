// SPDX-License-Identifier: GPL-3.0-only
// what the fuel costs, worked out from the readings and the price of a litre
#ifndef APPS_TRIP_COST_PAGE_COSTS_HPP
#define APPS_TRIP_COST_PAGE_COSTS_HPP
#include "apps/trip-cost/page/values.hpp"
#include "platform/sport-page/units.hpp"

namespace cost {
// money in cents or, with 10 in the name, in tenths of a euro; -1 for a part that is not known
struct Costs {
    int trip, now10, hour, average10, fill;
    int distance, used10;  // in the units shown

    // cents: the price of a litre, 0 without one
    Costs(const Values& v, const SportData& data, int cents, const units::Choice& u)
        : trip(-1), now10(-1), hour(-1), average10(-1), fill(-1), distance(-1), used10(-1) {
        const double economy = v.economy.economy(), flow = v.counter.flow();
        const double hundred = u.miles ? 1.609344 : 1;
        if (v.distance.known()) {
            const int km = v.distance.km();
            distance = u.miles ? rounded(km / 1.609344) : km;
            const double litres = economy < 0 ? -1 : economy * km / 100;
            if (litres >= 0) used10 = rounded(litres / gallon(u) * 10);
            if (litres >= 0 && cents) trip = rounded(litres * cents);
        }
        if (!cents) return;
        if (economy >= 0) average10 = rounded(economy * hundred * cents / 10);
        if (flow >= 0) hour = rounded(flow * cents);
        // below 5 km/h a cost per distance says nothing
        const bool moving = (data.valid & SPORT_KMH) && data.kmh >= 5 && data.kmh <= 400;
        if (flow >= 0 && moving) now10 = rounded(flow / data.kmh * 100 * hundred * cents / 10);
        if (v.level.stamp && v.full)
            fill = v.level.value < v.full ? (v.full - v.level.value) * cents : 0;
    }

    static bool gallons(const units::Choice& u) {
        return u.consumption == units::mpg_uk || u.consumption == units::mpg_us;
    }

private:
    static int rounded(double value) { return int(value + 0.5); }
    static double gallon(const units::Choice& u) {
        return !gallons(u) ? 1 : u.consumption == units::mpg_uk ? 4.54609 : 3.785411784;
    }
};
}
#endif
