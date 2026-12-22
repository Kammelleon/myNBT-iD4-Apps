// SPDX-License-Identifier: GPL-3.0-only
// the foreground run, both speed bars and the last and best times
#ifndef APPS_ACCELERATION_TIMER_BARS_BARS_HPP
#define APPS_ACCELERATION_TIMER_BARS_BARS_HPP
#include "apps/acceleration-timer/acceleration/acceleration.h"
#include "platform/sport-page/convert.hpp"
#include "platform/sport-page/dial.hpp"
#include "platform/sport-page/images.hpp"
#include "platform/sport-reader/sport-reader.h"

namespace sport_page {
struct Timer : ImageSet<200, 251> {
    void elapsed(unsigned ms, bool dash) {
        unsigned tenths = (ms + 50) / 100;
        if (tenths > 999) tenths = 999;
        const bool two = tenths >= 100;
        at(221) = dash ? 55760 : 55750 + (two ? tenths / 100 : tenths / 10);
        at(222) = dash || !two ? 55761 : 55750 + tenths / 10 % 10;
        at(223) = dash || two ? 55772 : 55762 + tenths % 10;
        at(224) = dash || !two ? 55772 : 55762 + tenths % 10;
    }

    void result(unsigned model, unsigned base, unsigned ms) {
        const unsigned tenths = (ms + 50) / 100;
        number(model, base, 3, tenths / 10, ms != 0);
        if (!ms) at(model) = base + 11;
        at(model+3) = base + 12 + (ms ? tenths % 10 : 10);
    }

    void speed(const AccelerationState& state, const SportData& data, int lower, int upper) {
        const bool valid = (data.valid & SPORT_KMH) && data.kmh >= 0 && data.kmh <= ACC_MAX_KMH;
        const int tenths = valid ? int(acceleration_speed(&state, data.kmh)) : 0;
        // round the digits only once from km/h, independently of the bar's tenths
        number(225, 55773, 3, state.imperial && valid ? units::mph(data.kmh) : data.kmh, valid);
        const unsigned lit = level(tenths - lower, upper - lower, dial::count);
        for (unsigned i = 0; i < dial::sectors; ++i) {
            at(205+i) = dial::image(55622, i, lit);
            at(213+i) = dial::image(55686, i, lit);
        }
    }

    void select(const AccelerationState& state, const SportData& data) {
        unsigned lower, upper;
        const unsigned index = acceleration_view(&state, &lower, &upper);
        const unsigned scale = index + ACC_INTERVALS * state.imperial;
        at(200) = 55600 + 2*state.imperial;
        at(201) = 55601 + 2*state.imperial;
        at(202) = 55604 + scale;
        at(203) = 55610 + scale;
        at(204) = 55616 + scale;
        const AccelerationRun& run = state.runs[index];
        const bool dash = !state.armed && (run.phase == ACC_WAITING || run.phase == ACC_ABORTED);
        elapsed(state.armed ? 0 : run.elapsed_ms, dash);
        speed(state, data, lower, upper);
        for (unsigned i = 0; i < ACC_INTERVALS; ++i) {
            result(228+8*i, 55785, state.runs[i].last_ms);
            result(232+8*i, 55808, state.runs[i].best_ms);
        }
    }
};
}
#endif
