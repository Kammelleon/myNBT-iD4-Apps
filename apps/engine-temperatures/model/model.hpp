// SPDX-License-Identifier: GPL-3.0-only
// temperature and warm-up values shared by the page and painter
#ifndef ENGINE_TEMPERATURES_MODEL_HPP
#define ENGINE_TEMPERATURES_MODEL_HPP
#include <stdint.h>

namespace temperatures {
enum { missing = -1000 };
enum { no_eta = -1, under_minute = 0 };
enum WarmState { unavailable, cold, warming, ready };
enum TimerState { hidden, running, warm_after };

struct Row {
    WarmState state;
    int trend_tenths_per_min, eta_min;
};

struct WarmupView {
    Row coolant, oil;
    TimerState timer;
    uint64_t elapsed_s;
};

}
#endif
