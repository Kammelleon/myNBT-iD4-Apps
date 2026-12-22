// SPDX-License-Identifier: GPL-3.0-only
// elapsed time and live speed for the foreground run, with last and best times for all intervals
#ifndef APPS_ACCELERATION_TIMER_GAUGES_GAUGES_HPP
#define APPS_ACCELERATION_TIMER_GAUGES_GAUGES_HPP
#include "apps/acceleration-timer/acceleration/acceleration.h"
#include "platform/sport-page/convert.hpp"
#include "platform/sport-page/dial.hpp"
#include "platform/sport-page/images.hpp"
#include "platform/sport-reader/sport-reader.h"

namespace sport_page {
struct Timer : ImageSet<200, 248> {
    void elapsed(unsigned ms, bool dash) {
        unsigned tenths = (ms + 50) / 100;
        if (tenths > 999) tenths = 999;
        const bool two = tenths >= 100;
        at(202) = dash ? 55750 : 55740 + (two ? tenths / 100 : tenths / 10);
        at(203) = dash || !two ? 55751 : 55740 + tenths / 10 % 10;
        at(204) = dash || two ? 55762 : 55752 + tenths % 10;
        at(205) = dash || !two ? 55762 : 55752 + tenths % 10;
    }

    void result(unsigned model, unsigned base, unsigned ms) {
        const unsigned tenths = (ms + 50) / 100;
        number(model, base, 3, tenths / 10, ms != 0);
        at(model+3) = base + (ms ? 12 + tenths % 10 : 22);
    }

    void select(const AccelerationState& state, const SportData& data) {
        unsigned lower, upper;
        const unsigned index = acceleration_view(&state, &lower, &upper);
        const AccelerationRun& run = state.runs[index];
        at(200) = 55600 + 3*state.imperial + index;
        at(201) = at(200) + 6;
        const bool dash = !state.armed && (run.phase == ACC_WAITING || run.phase == ACC_ABORTED);
        elapsed(state.armed ? 0 : run.elapsed_ms, dash);
        const bool valid = (data.valid & SPORT_KMH) && data.kmh >= 0 && data.kmh <= ACC_MAX_KMH;
        const int speed = valid ? int(acceleration_speed(&state, data.kmh)) : 0;
        // the digits round once from km/h; the tenths of the bar would round a second time
        number(206, 55763, 3, state.imperial ? units::mph(data.kmh) : data.kmh, valid);
        const unsigned lit = level(speed - int(lower), upper-lower, dial::count);
        for (unsigned i = 0; i < dial::sectors; ++i) {
            at(209+i) = dial::image(55612, i, lit);
            at(217+i) = dial::image(55676, i, lit);
        }
        for (unsigned i = 0; i < ACC_INTERVALS; ++i) {
            result(225+8*i, 55775, state.runs[i].last_ms);
            result(229+8*i, 55798, state.runs[i].best_ms);
        }
    }
};
}
#endif
