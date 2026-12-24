// SPDX-License-Identifier: GPL-3.0-only
// what every style of the page draws, in metric units
#ifndef APPS_PARTICULATE_FILTER_FILTER_VIEW_HPP
#define APPS_PARTICULATE_FILTER_FILTER_VIEW_HPP
#include "platform/sport-page/convert.hpp"
#include "platform/sport-page/units.hpp"

namespace particulate {

struct Value {
    int number;
    bool valid;
};

struct View {
    enum State { nothing, unset, waiting, unknown, idle, running, completed, stopped, locked, states };
    enum { gaps = 4, soot_full_dg = 400 };

    State state;
    Value soot_dg, exhaust_c, drop_mbar, since_km, average_km, count;
    Value gap_km[gaps];  // between the last five regenerations, the newest first
    unsigned seconds;
    bool timed, whole;

    bool burning() const { return state == running; }

    static Value shown_c(const Value& v, bool fahrenheit) {
        const Value out = {fahrenheit ? units::fahrenheit(v.number) : v.number, v.valid};
        return out;
    }
    static Value shown_km(const Value& v, bool miles) {
        const Value out = {miles ? units::mph(v.number) : v.number, v.valid};
        return out;
    }
};

}
#endif
