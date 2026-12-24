// SPDX-License-Identifier: GPL-3.0-only
// follows one visit's regenerations from what the engine control unit reports, without guessing any of it
#ifndef APPS_PARTICULATE_FILTER_FILTER_REGENERATION_HPP
#define APPS_PARTICULATE_FILTER_FILTER_REGENERATION_HPP
#include <stdint.h>

namespace particulate {

// one round of answers: the unit's own words, and the readings that are fresh
struct Report {
    uint64_t ms, distance_ms;  // when the words and the distance were read
    bool active, locked, exhaust_known, distance_known;
    int exhaust_c;
    unsigned distance_m;  // since the last successful regeneration

    explicit Report(uint64_t stamp = 0) : ms(stamp), distance_ms(stamp), active(false), locked(false),
                                          exhaust_known(false), distance_known(false), exhaust_c(0), distance_m(0) {}
    bool hot() const { return exhaust_known && exhaust_c >= 450; }
};

// The unit's word starts a regeneration, heat alone never does. Some units take their word back while the filter still
// burns, so hot exhaust carries it on. A distance that starts again is success, cooling down without that is none.
class Regeneration {
public:
    enum State { waiting, unsure, idle, running, completed, stopped, locked };
    enum { cool_ms = 180000, gap_ms = 10000, fall_m = 500, shown_ms = 600000 };

    Regeneration() : state_(waiting), quiet_(true), calm_(false), seen_idle_(false), whole_(false), spent_(false),
                     known_(false), falls_(false), distance_m_(0), low_m_(0), last_ms_(0), end_ms_(0), run_ms_(0),
                     burn_ms_(0), cold_ms_(0), low_run_ms_(0) {}

    State state() const { return quiet_ ? waiting : state_; }
    // how long it was seen burning; whole when its start was seen and no answer was missed since
    unsigned seconds() const { return unsigned(burn_ms_ / 1000); }
    bool whole() const { return whole_; }
    bool timed() const { return state() == running || (burn_ms_ && (state() == completed || state() == stopped)); }

    // the unit has stopped answering
    void silence() { quiet_ = true; }

    void feed(const Report& now) {
        const uint64_t before = last_ms_, away = now.ms > before ? now.ms - before : uint64_t(cool_ms) + 1;
        const uint64_t step = away > gap_ms ? 0 : away;
        last_ms_ = now.ms;
        quiet_ = false;
        if (!step) lose(away);
        if (!now.active) spent_ = false;
        const bool again = startsAgain(now, step ? before : now.ms);
        if (state_ == running) carry(now, step);
        if (again) finish(completed, low_run_ms_);
        else if (state_ != running) settle(now);
        seen_idle_ = !now.active;
    }

private:
    // nobody knows what happened in the meantime; after a long one not even whether it is the same regeneration
    void lose(uint64_t away) {
        calm_ = seen_idle_ = false;
        if (state_ != running) return;
        whole_ = false;
        if (away > cool_ms) state_ = unsure;
    }

    // the distance fell and stays down: one odd answer proves nothing. The success was when it was first read low.
    bool startsAgain(const Report& now, uint64_t before) {
        if (!now.distance_known) return false;
        const bool low = known_ && now.distance_m + fall_m < distance_m_;
        const bool again = low && falls_ && now.distance_m >= low_m_;
        if (low && !again) low_run_ms_ = run_ms_ + (now.distance_ms > before ? now.distance_ms - before : 0);
        falls_ = low && !again;
        low_m_ = now.distance_m;
        if (!low || again) distance_m_ = now.distance_m;
        known_ = true;
        return again;
    }

    // without a cool reading since it began to watch, the page cannot tell a load from a regeneration under way
    void settle(const Report& now) {
        if (now.active && !spent_) {
            state_ = running;
            calm_ = false;
            run_ms_ = burn_ms_ = cold_ms_ = low_run_ms_ = 0;
            whole_ = seen_idle_;
            return;
        }
        if (now.active) return;
        calm_ = calm_ || (now.exhaust_known && !now.hot());
        const bool ended = state_ == completed || state_ == stopped;
        if (now.locked) state_ = locked;
        else if (ended && last_ms_ - end_ms_ <= shown_ms) return;
        else if (calm_ || now.exhaust_known) state_ = calm_ ? idle : unsure;
        else if (state_ == locked) state_ = unsure;
    }

    // only what was read counts: time that burns, and time that is cool
    void carry(const Report& now, uint64_t step) {
        run_ms_ += step;
        if (now.active || (now.hot() && !now.locked)) {
            burn_ms_ = run_ms_;
            cold_ms_ = 0;
        } else if (now.locked) {
            state_ = locked;
        } else if (!now.exhaust_known) {
            state_ = unsure;
        } else if ((cold_ms_ += step) > cool_ms) {
            finish(stopped, burn_ms_);
        }
    }

    // a unit that keeps its word up after the success does not start another one with it
    void finish(State how, uint64_t burnt) {
        burn_ms_ = state_ == running ? burnt : 0;
        state_ = how;
        end_ms_ = last_ms_;
        spent_ = true;
    }

    State state_;
    bool quiet_, calm_, seen_idle_, whole_, spent_, known_, falls_;
    unsigned distance_m_, low_m_;
    uint64_t last_ms_, end_ms_, run_ms_, burn_ms_, cold_ms_, low_run_ms_;
};

}
#endif
