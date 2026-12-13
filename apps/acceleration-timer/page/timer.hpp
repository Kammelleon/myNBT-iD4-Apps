// SPDX-License-Identifier: GPL-3.0-only
// select elapsed tenths, results and trace levels from the sampled run
#ifndef APPS_ACCELERATION_TIMER_PAGE_TIMER_HPP
#define APPS_ACCELERATION_TIMER_PAGE_TIMER_HPP
#include "platform/sport-page/images.hpp"
#include "platform/sport-reader/sport-reader.h"
#include "apps/acceleration-timer/acceleration/acceleration.h"

namespace sport_page {
struct Timer : ImageSet<201, 257> {
    void elapsed(unsigned ms, bool blank) {
        const unsigned tenths = (ms + 50) / 100;
        unsigned n = tenths / 10;
        const unsigned count = n >= 100 ? 3 : n >= 10 ? 2 : 1;
        for (unsigned i = 0; i < 3; ++i) {
            at(203+i) = 55012;
            at(206+i) = 55621;
        }
        if (blank) return;
        at(205+count) = 55611 + tenths % 10;
        for (unsigned i = count; i; --i, n /= 10) at(202+i) = 55001 + n % 10;
    }

    void result(unsigned model, unsigned base, unsigned ms) {
        const unsigned tenths = (ms + 50) / 100;
        at(model) = base + (ms ? tenths / 10 : 121);
        at(model+1) = base + 122 + (ms ? tenths % 10 : 10);
    }

    static unsigned height(const AccelerationRun& run, unsigned ms, int lower, int range) {
        unsigned i = 1;
        while (i < run.count && run.trace[i].elapsed_ms < ms) ++i;
        const AccelerationPoint& a = run.trace[i-1];
        const AccelerationPoint& b = i < run.count ? run.trace[i] : a;
        const int span = i < run.count ? int(b.elapsed_ms - a.elapsed_ms) : 1;
        const int delta = (a.kmh - lower)*span + (b.kmh - a.kmh)*int(ms - a.elapsed_ms);
        return 2 + level(delta, range*span, 14);
    }

    void chart(const AccelerationRun& run, unsigned lower, unsigned range, bool ready) {
        const unsigned spans_ms[] = {5000, 10000, 20000, 30000, 60000, 120000};
        const unsigned ms = ready ? 0 : run.elapsed_ms;
        // the axis follows the displayed tenths, so a 10.0 s run fills the 10 s axis
        unsigned axis = 0;
        while (axis < 5 && (ms + 50) / 100 * 100 > spans_ms[axis]) ++axis;
        at(214) = 55666 + axis;
        const unsigned count = level(ms, spans_ms[axis], 28);
        for (unsigned i = 0; i < 28; ++i) {
            unsigned id = 55672;
            if (i < count && run.count) {
                const unsigned stamp = count == 1 ? ms : ms*i/(count-1);
                id += height(run, stamp, lower, range);
                if (run.phase == ACC_RUNNING && i+1 == count) id += 16;
            }
            at(215+i) = id;
        }
    }

    void select(const AccelerationState& state, const SportData& data) {
        unsigned lower, upper;
        const unsigned index = acceleration_view(&state, &lower, &upper);
        const AccelerationRun& run = state.runs[index];
        const unsigned status[] = {55605, 55607, run.new_best ? 55609u : 55608u, 55610};
        at(201) = 55602 + index;
        at(202) = state.armed ? 55606 : status[run.phase];
        elapsed(state.armed ? 0 : run.elapsed_ms, !state.armed && run.phase == ACC_ABORTED);
        const bool valid = (data.valid & SPORT_KMH) && data.kmh >= 0 && data.kmh <= ACC_MAX_KMH;
        number(209, 55017, 3, data.kmh, valid);
        const int kmh = valid ? data.kmh : 0;
        at(212) = 55622 + level(kmh - int(lower), upper-lower, 40);
        at(213) = 55663 + index;
        chart(run, lower, upper-lower, state.armed);
        for (unsigned i = 0; i < ACC_INTERVALS; ++i) {
            at(243+i) = 55705 + 2*i + (i == index);
            result(246+4*i, 55711, state.runs[i].last_ms);
            result(248+4*i, 55844, state.runs[i].best_ms);
        }
    }
};
}
#endif
