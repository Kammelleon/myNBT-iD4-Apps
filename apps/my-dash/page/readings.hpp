// SPDX-License-Identifier: GPL-3.0-only
// what the page knows about the car
#ifndef APPS_MY_DASH_PAGE_READINGS_HPP
#define APPS_MY_DASH_PAGE_READINGS_HPP
#include "apps/my-dash/page/fuel.hpp"
#include "platform/sport-page/units.hpp"

namespace dash {
// the order of the channels file, as in installer/channels.js
enum Channel { boost, target, rail, rail_target, lambda, lambda_target, charge, ambient, oil, gearbox, volts, flap,
               drive, water_target, pressure, pressure_target, used };

struct Reading {
    uint64_t stamp, asked;
    double value;
    bool fresh() const { return stamp != 0; }
};

struct State {
    Reading r[used];
    double peak;  // the highest boost pressure of the last two seconds, while peak_ms is set
    uint64_t peak_ms;
    Counter counter;
    Value range, tank, percent, cabin10;
    int water, engine_oil;
    bool has_water, has_oil;
    bool manual;  // charge air stands in for the gearbox oil, and the cabin for charge air
    bool diesel;  // other scales, soot for the oil pressure
    units::Choice u;  // metric while zero
    bool has_mhd, has_drive, has_cooling;  // the buttons chosen at the install; without one its symbol is blank
    bool one_map;  // the engine unit has no MultiMap, so there are no numbers to show
    int consumption10;
    bool moving, runs;
    unsigned drive_icon, flap_icon, map_icon, cooling_icon;
};

struct Limits {
    double low, high;
    unsigned keep_ms;  // how long a reading stands without a newer one
};
inline const Limits& limits(unsigned channel) {
    static const Limits table[used] = {
        {300, 5200, 4000}, {300, 5200, 9000}, {0, 40, 60000}, {0, 40, 60000}, {0, 40, 4000}, {0, 40, 60000},
        {-48, 200, 60000}, {500, 1200, 180000}, {-40, 200, 60000}, {-40, 200, 60000}, {6.5, 20, 60000}, {0, 255, 60000},
        {0, 255, 60000}, {70, 115, 60000}, {0, 12000, 20000}, {0, 12000, 40000}};
    return table[channel];
}
}
#endif
