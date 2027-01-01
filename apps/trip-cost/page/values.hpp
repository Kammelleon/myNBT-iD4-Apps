// SPDX-License-Identifier: GPL-3.0-only
// the readings a cost is worked out from
#ifndef APPS_TRIP_COST_PAGE_VALUES_HPP
#define APPS_TRIP_COST_PAGE_VALUES_HPP
#include "apps/trip-cost/page/distance.hpp"
#include "apps/trip-cost/page/fuel.hpp"

namespace cost {
enum Route { consumption, fuel, average, odometer, routes };

struct Values {
    Counter counter;
    Distance distance;
    Value level, economy;
    int full;  // litres in a full tank, 0 when nobody knows

    void deliver(unsigned route, const char* text, uint64_t ms) {
        if (route == consumption) counter.push(text, ms);
        else if (route == fuel) level.read(text, ms, "fuel", "tanklevel", 0, 99);
        else if (route == average) economy.consumption(text, ms);
        else if (route == odometer) {
            Value total;
            total.read(text, ms, "odometer", 0, 0, 999999);
            if (total.stamp) distance.odometer(total.value);
        }
    }

    void expire(uint64_t ms) {
        counter.expire(ms);
        if (!recent(ms, level.stamp, 5000)) level = Value();
        if (!recent(ms, economy.stamp, 5000)) economy = Value();
    }
};
}
#endif
