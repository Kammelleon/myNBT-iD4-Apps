// SPDX-License-Identifier: GPL-3.0-only
// fixed-point fits and warm-up timing for delivered CDS readings
#include "apps/engine-temperatures/page/warmup.hpp"

namespace temperatures {
void Trend::record(int value, uint64_t now_ms) {
    if (value == missing) return;
    if (now_ms - last_valid_ms_ >= expiry_ms) count_ = 0;
    last_valid_ms_ = now_ms;
    if (count_ && now_ms - points_[(next_ + capacity - 1) % capacity].ms < trend_step_ms) return;
    points_[next_].ms = now_ms;
    points_[next_].value = value;
    next_ = (next_ + 1) % capacity;
    if (count_ < capacity) ++count_;
}

Trend::Fit Trend::fit(uint64_t now_ms) const {
    int64_t n = 0, x = 0, y = 0, xx = 0, xy = 0;
    uint64_t span_ms = 0, newest_age_ms = 0;
    for (unsigned i = 0; i < count_; ++i) {
        const Point& point = points_[(next_ + capacity - 1 - i) % capacity];
        const uint64_t age_ms = now_ms - point.ms;
        if (age_ms > trend_window_ms) break;
        if (i == 0) newest_age_ms = age_ms;
        span_ms = age_ms - newest_age_ms;
        const int64_t elapsed_ms = -int64_t(age_ms);
        ++n;
        x += elapsed_ms;
        y += point.value;
        xx += elapsed_ms * elapsed_ms;
        xy += elapsed_ms * point.value;
    }
    Fit result = {0, 0};
    if (n >= 6 && span_ms >= trend_span_ms) {
        result.rate = (n * xy - x * y) * 600000;
        result.variance = n * xx - x * x;
    }
    return result;
}

Row Trend::row(int value, int target_c, uint64_t now_ms) const {
    Row out = {unavailable, 0, no_eta};
    if (value == missing) return out;

    const Fit trend = fit(now_ms);
    const int64_t magnitude = trend.rate < 0 ? -trend.rate : trend.rate;
    if (trend.variance && magnitude >= 2 * trend.variance) {
        const int rounded = int((magnitude + trend.variance / 2) / trend.variance);
        out.trend_tenths_per_min = trend.rate < 0 ? -rounded : rounded;
    }
    if (value >= target_c) out.state = ready;
    else if (value >= warm_band_c || out.trend_tenths_per_min > 0) out.state = warming;
    else out.state = cold;

    if (out.state == warming && out.trend_tenths_per_min > 0) {
        const int64_t remaining = int64_t(target_c - value) * 10 * trend.variance;
        if (remaining < trend.rate) out.eta_min = under_minute;
        else if (remaining <= 30 * trend.rate) out.eta_min = int((remaining + trend.rate / 2) / trend.rate);
    }
    return out;
}

void Warmup::record(const Readings& values, uint64_t now_ms) {
    sample_.values = values;
    sample_.received = now_ms;
    coolant_.record(values.coolant, now_ms);
    oil_.record(values.oil, now_ms);
    freeze(now_ms);
}

void Warmup::engine(int rpm, uint64_t now_ms) {
    rpm_ = rpm;
    rpm_ms_ = now_ms;
    if (rpm > 0 && !first_running_ms_) first_running_ms_ = now_ms;
    freeze(now_ms);
}

bool Warmup::runningAt(uint64_t now_ms) const {
    return rpm_ > 0 && now_ms >= rpm_ms_ && now_ms - rpm_ms_ < expiry_ms;
}

void Warmup::freeze(uint64_t now_ms) {
    if (ready_ms_ || !first_running_ms_ || !runningAt(now_ms)) return;
    const Readings values = sample_.at(now_ms);
    if (values.coolant >= coolant_target_c && values.oil >= oil_target_c) ready_ms_ = now_ms;
}

WarmupView Warmup::view(uint64_t now_ms) const {
    const Readings values = sample_.at(now_ms);
    WarmupView out = {coolant_.row(values.coolant, coolant_target_c, now_ms),
                      oil_.row(values.oil, oil_target_c, now_ms), hidden, 0};
    if (ready_ms_) {
        out.timer = warm_after;
        out.elapsed_s = (ready_ms_ - first_running_ms_) / 1000;
    } else if (first_running_ms_ && runningAt(now_ms)) {
        out.timer = running;
        out.elapsed_s = (now_ms - first_running_ms_) / 1000;
    }
    return out;
}
}
