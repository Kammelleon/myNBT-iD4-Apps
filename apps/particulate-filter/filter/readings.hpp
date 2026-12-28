// SPDX-License-Identifier: GPL-3.0-only
// the raw replies of the engine control unit, their scales, ranges and ages
#ifndef APPS_PARTICULATE_FILTER_FILTER_READINGS_HPP
#define APPS_PARTICULATE_FILTER_FILTER_READINGS_HPP
#include "apps/particulate-filter/filter/regeneration.hpp"
#include "apps/particulate-filter/filter/view.hpp"
#include "platform/sport-channels/sport-channels.hpp"

namespace particulate {
// the order of reader/files.cpp and installer/channels.js; neighbours are read together
enum Channel { mode, lock, soot, exhaust, drop, distance, average, count, mark, channels = mark + View::gaps + 1 };
enum { state_bit = channels, requested, requested_old, file_lines };  // the popup's, behind the page's

class Readings {
public:
    enum { fresh_ms = 10000, slow_ms = 900000, count_ms = 60000, marks_ms = 300000, active_bit = 2 };

    Readings() { reset(); }

    void reset() {
        for (unsigned i = 0; i < channels; ++i) {
            stamp_[i] = 0;
            value_[i] = 0;
            refused_[i] = false;
        }
        regeneration_ = Regeneration();
        now_ms_ = fed_ms_ = 0;
        alone_ = false;
    }

    const Regeneration& regeneration() const { return regeneration_; }
    unsigned word(unsigned i) const { return unsigned(value_[i]); }
    bool known(unsigned i, uint64_t limit_ms = fresh_ms) const {
        return stamp_[i] && now_ms_ >= stamp_[i] && now_ms_ - stamp_[i] <= limit_ms;
    }

    void refuse(unsigned i) { refused_[i] = true; }

    // what changes while the engine runs is asked all the time, the counters now and then and after a success
    unsigned wanted(uint64_t now) const {
        unsigned mask = 0;
        for (unsigned i = 0; i < channels; ++i) {
            const uint64_t period = i < average ? 0 : i < mark ? uint64_t(count_ms) : uint64_t(marks_ms);
            if (!refused_[i] && (!stamp_[i] || now >= stamp_[i] + period)) mask |= 1u << i;
        }
        return mask;
    }

    // false for a reply that no engine can mean
    bool reply(unsigned i, const sport::ChannelScale& scale, unsigned raw, uint64_t ms) {
        // a lock that did not answer in between is passed over
        if (i == mode && alone_) follow();
        const double value = sport::scaled(scale, raw);
        const bool good = ms && allowed(i, raw, value);
        if (ms > now_ms_) now_ms_ = ms;
        stamp_[i] = good ? ms : 0;
        value_[i] = good ? value : 0;
        alone_ = alone_ || i == mode;
        if (i == lock || (i == mode && refused_[lock])) follow();
        return good;
    }

    void expire(uint64_t now) {
        now_ms_ = now;
        if (!known(mode)) regeneration_.silence();
    }

    View view() const {
        View v = View();
        v.state = state();
        v.soot_dg = shown(soot, 10, fresh_ms);
        v.exhaust_c = shown(exhaust, 1, fresh_ms);
        v.drop_mbar = shown(drop, 1, fresh_ms);
        v.since_km = shown(distance, 0.001, fresh_ms);
        v.average_km = shown(average, 1, slow_ms);
        v.count = shown(count, 1, slow_ms);
        for (unsigned i = 0; i < View::gaps; ++i) v.gap_km[i] = gap(i);
        v.seconds = regeneration_.seconds();
        v.timed = regeneration_.timed();
        v.whole = regeneration_.whole();
        return v;
    }

private:
    static bool allowed(unsigned i, unsigned raw, double value) {
        switch (i) {
            case mode: return raw != 0xFFFFFFFFu;
            case lock: return raw != 0xFF;
            case soot: return value >= 0 && value <= 500;
            case exhaust: return value > -50 && value <= 1200;
            case drop: return value >= -200 && value <= 1500;
            case distance: return value < 1e8;
            case average: return value >= 1 && value < 10000;
            case count: return raw != 0xFFFF;
            default: return value > 0 && value < 2e9;
        }
    }

    static int rounded(double value) { return int(value < 0 ? value - 0.5 : value + 0.5); }

    Value shown(unsigned i, double factor, uint64_t limit_ms) const {
        const Value v = {known(i, limit_ms) ? rounded(value_[i] * factor) : 0, known(i, limit_ms)};
        return v;
    }

    // The engine's own mileage at each success differs from the dashboard's, so only the steps mean anything.
    Value gap(unsigned i) const {
        const double metres = value_[mark + i] - value_[mark + i + 1];
        const bool both = known(mark + i, slow_ms) && known(mark + i + 1, slow_ms);
        const Value v = {rounded(metres / 1000), both && metres > 0 && metres < 1e7};
        return v;
    }

    void follow() {
        alone_ = false;
        if (!known(mode)) return;
        Report now(stamp_[mode]);
        now.active = word(mode) & active_bit;
        now.locked = known(lock) && word(lock);
        now.exhaust_known = known(exhaust);
        now.exhaust_c = rounded(value_[exhaust]);
        // one answer counts once, however often the others come
        now.distance_known = known(distance) && stamp_[distance] != fed_ms_;
        now.distance_m = word(distance);
        now.distance_ms = stamp_[distance];
        fed_ms_ = stamp_[distance];
        const Regeneration::State before = regeneration_.state();
        regeneration_.feed(now);
        if (regeneration_.state() == Regeneration::completed && before != Regeneration::completed)
            for (unsigned i = average; i < channels; ++i) stamp_[i] = 0;
    }

    View::State state() const {
        static const View::State states[] = {View::waiting, View::unknown, View::idle, View::running, View::completed,
                                             View::stopped, View::locked};
        const Regeneration::State now = regeneration_.state();
        if (known(mode)) return now == Regeneration::waiting && refused_[exhaust] ? View::unknown : states[now];
        for (unsigned i = soot; i < average; ++i)
            if (known(i)) return View::unknown;
        return View::waiting;
    }

    uint64_t stamp_[channels], now_ms_, fed_ms_;
    double value_[channels];
    bool refused_[channels], alone_;
    Regeneration regeneration_;
};

}
#endif
