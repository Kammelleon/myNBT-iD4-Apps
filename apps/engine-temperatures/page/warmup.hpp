// SPDX-License-Identifier: GPL-3.0-only
// warm-up readings, trend history and engine session timing
#ifndef ENGINE_TEMPERATURES_WARMUP_HPP
#define ENGINE_TEMPERATURES_WARMUP_HPP

#include "apps/engine-temperatures/page/temperatures.hpp"

namespace temperatures {
enum { coolant_target_c = 90, oil_target_c = 85, warm_band_c = 80 };
enum { trend_window_ms = 120000, trend_span_ms = 60000, trend_step_ms = 1000 };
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

class Trend {
public:
    Trend() : next_(0), count_(0), last_valid_ms_(0) {}
    void record(int value, uint64_t now_ms);
    Row row(int value, int target_c, uint64_t now_ms) const;

private:
    enum { capacity = trend_window_ms / trend_step_ms + 1 };
    struct Point { uint64_t ms; int value; };
    struct Fit { int64_t rate, variance; };
    Fit fit(uint64_t now_ms) const;
    Point points_[capacity];
    unsigned next_, count_;
    uint64_t last_valid_ms_;
};

class Warmup {
public:
    Warmup() : rpm_(missing), rpm_ms_(0), first_running_ms_(0), ready_ms_(0) {}
    void record(const Readings& values, uint64_t now_ms);
    void engine(int rpm, uint64_t now_ms);
    WarmupView view(uint64_t now_ms) const;
    Sample sample() const { return sample_; }
    uint64_t rpmReceived() const { return rpm_ms_; }

private:
    bool runningAt(uint64_t now_ms) const;
    void freeze(uint64_t now_ms);
    Sample sample_;
    Trend coolant_, oil_;
    int rpm_;
    uint64_t rpm_ms_, first_running_ms_, ready_ms_;
};
}
#endif
