// SPDX-License-Identifier: GPL-3.0-only
// speed on the foreground interval's scale, elapsed time and results for all three runs
#ifndef APPS_ACCELERATION_TIMER_CLASSIC_CLASSIC_HPP
#define APPS_ACCELERATION_TIMER_CLASSIC_CLASSIC_HPP
#include "apps/acceleration-timer/acceleration/acceleration.h"
#include "platform/sport-page/classic.hpp"

namespace sport_page {
struct Timer : ClassicSet<31, 49, 22> {
    enum Word { scale, speed_value = 5, speed_unit, speed_name, interval, interval_unit, seconds, last, best,
                names, last_times = names + ACC_INTERVALS, best_times = last_times + ACC_INTERVALS };

    void elapsed(unsigned ms, bool dash) {
        const unsigned tenths = ms >= 99900 ? 999 : (ms + 50) / 100;
        const unsigned zero = 55066, hyphen = zero + 10, space = zero + 11, point = zero + 12;
        at(40) = dash || tenths < 100 ? space : zero + tenths / 100;
        at(41) = dash ? space : zero + tenths / 10 % 10;
        at(42) = dash ? space : point;
        at(43) = dash ? hyphen : zero + tenths % 10;
    }

    void speed(const AccelerationState& state, const SportData& data, unsigned lower, unsigned upper) {
        const bool valid = (data.valid & SPORT_KMH) && data.kmh >= 0 && data.kmh <= ACC_MAX_KMH;
        const int tenths = valid ? int(acceleration_speed(&state, data.kmh)) : 0;
        // the 60-130 mph run needs a scale to 140 for four equal steps of 20
        const unsigned end = upper == 1300 ? 1400 : upper;
        at(31) = 55000;
        gauge(32, 55001, level(tenths - int(lower), end - lower, dial::count), valid);
        for (unsigned i = 0; i <= 4; ++i) whole(scale + i, lower / 10 + (end - lower) * i / 40, true);
        whole(speed_value, state.imperial && valid ? units::mph(data.kmh) : data.kmh, valid);
        word(speed_unit, state.imperial ? "mph" : "km/h");
        word(speed_name, "Speed");
    }

    void select(const AccelerationState& state, const SportData& data) {
        unsigned lower, upper;
        const unsigned index = acceleration_view(&state, &lower, &upper);
        const AccelerationRun& run = state.runs[index];
        speed(state, data, lower, upper);
        const bool dash = !state.armed && (run.phase == ACC_WAITING || run.phase == ACC_ABORTED);
        elapsed(state.armed ? 0 : run.elapsed_ms, dash);
        for (unsigned i = 44; i <= 49; ++i) at(i) = 63533;
        word(seconds, "s");
        word(last, "Last");
        word(best, "Best");
        for (unsigned i = 0; i < ACC_INTERVALS; ++i) {
            const AccelerationGoal& goal = *acceleration_goal(&state, i);
            if (goal.distance) word(names + i, "\xBC mile");
            else snprintf(texts[names + i], word_size, "%d - %d", goal.lower / 10, goal.upper / 10);
            const AccelerationRun& result = state.runs[i];
            fraction(last_times + i, (result.last_ms + 50) / 100, result.last_ms != 0, 1);
            fraction(best_times + i, (result.best_ms + 50) / 100, result.best_ms != 0, 1);
        }
        word(interval, texts[names + index]);
        word(interval_unit, acceleration_goal(&state, index)->distance ? "" : texts[speed_unit]);
    }
};
}
#endif
