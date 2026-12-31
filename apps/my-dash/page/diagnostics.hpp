// SPDX-License-Identifier: GPL-3.0-only
// which values the control units are asked for, how often, and what they answered
#ifndef APPS_MY_DASH_PAGE_DIAGNOSTICS_HPP
#define APPS_MY_DASH_PAGE_DIAGNOSTICS_HPP
#include "apps/my-dash/page/readings.hpp"
#include "platform/sport-channels/sport-channels.hpp"

namespace dash {
enum { settle_ms = 4000, peak_ms = 2000, opening_ms = 8000, apart_ms = 700 };

class Diagnostics {
public:
    Diagnostics() : refused_(0), diesel_(false) {}
    void useDiesel(bool diesel) { diesel_ = diesel; }

    // null when there is no valid channels file; nothing is asked then
    void use(const sport::ChannelScale* scales) {
        refused_ = 0;
        for (unsigned i = 0; i < used; ++i) {
            if (scales) scales_[i] = scales[i];
            if (!scales || !scales[i].present) refused_ |= 1u << i;
        }
    }

    bool refused(unsigned i) const { return (refused_ >> i) & 1; }
    void refuse(unsigned i) { refused_ |= 1u << i; }
    unsigned did(unsigned i) const { return scales_[i].did; }

    // when a value is asked again; the boost target belongs to the bar, the oil pressure changes with the engine speed
    static unsigned every(unsigned i) {
        return i == target ? 2000 : i == ambient ? 60000 : i == pressure ? 5000 : i == pressure_target ? 10000 :
            18000 + i * apart_ms;
    }

    // Boost and lambda in every round, of the others one at a time. One without an answer makes the reader rest for
    // five seconds, so after the start of a visit it is left to one second in every 30.
    unsigned wanted(const Reading* r, uint64_t now, uint64_t since, uint64_t running) const {
        const unsigned fast = 1u << boost | 1u << lambda;
        const bool opening = !since || now - since < opening_ms, second_try = now % 30000 < 1000;
        unsigned next = 0, silent = 0;
        uint64_t oldest = 0, last = 0;
        for (unsigned i = 0; i < used; ++i) {
            if ((fast | refused_) & (1u << i)) continue;
            const uint64_t asked = r[i].asked;
            uint64_t due = asked + every(i);
            // the drive read before the engine ran does not count, so it is asked again right away
            if (i == drive && running && asked < running + settle_ms) due = running + settle_ms;
            if (asked > last) last = asked;
            if (asked && now < due) continue;
            if (!asked || now - due > 9000) silent |= 1u << i;
            else if (!next || due < oldest) next = 1u << i, oldest = due;
        }
        if (now < last + apart_ms) next = 0;
        return (fast | next | (opening || second_try ? silent : 0)) & ~refused_;
    }

    // true for the first answer of a visit
    bool answer(State& state, unsigned i, unsigned raw, uint64_t ms) const {
        const sport::ChannelScale& c = scales_[i];
        const Limits& limit = limits(i);
        // a diesel's rail goes to 250 MPa
        const double high = diesel_ && (i == rail || i == rail_target) ? 260 : limit.high;
        Reading& r = state.r[i];
        const bool first = !r.asked;
        r.asked = ms;
        r.value = sport::scaled(c, raw);
        // an oil sensor that is not there answers exactly zero
        const bool absent = i == oil && r.value > -0.004 && r.value < 0.004;
        const bool wide = c.bytes < 4 && raw >> (8 * c.bytes);
        r.stamp = !wide && !absent && r.value >= limit.low && r.value <= high ? ms : 0;
        if (i == boost && r.stamp && (!state.peak_ms || r.value >= state.peak)) {
            state.peak = r.value;
            state.peak_ms = ms;
        }
        return first;
    }

private:
    sport::ChannelScale scales_[sport::maxChannels];
    unsigned refused_;
    bool diesel_;
};

inline void expire(State& state, uint64_t now) {
    for (unsigned i = 0; i < used; ++i)
        if (!recent(now, state.r[i].stamp, limits(i).keep_ms)) state.r[i].stamp = 0;
    if (!recent(now, state.peak_ms, peak_ms)) state.peak_ms = 0;
    state.counter.expire(now);
    Value* values[] = {&state.range, &state.tank, &state.percent, &state.cabin10};
    for (unsigned i = 0; i < 4; ++i)
        if (!recent(now, values[i]->stamp, 5000)) *values[i] = Value();
}
}
#endif
