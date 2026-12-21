// SPDX-License-Identifier: GPL-3.0-only
// the driver's presses on On and Off, the one run of nbt_xdrive they lead to and what the page says about it
#ifndef APPS_XDRIVE_PAGE_CONTROL_HPP
#define APPS_XDRIVE_PAGE_CONTROL_HPP
#include "apps/xdrive/page/outcomes.hpp"
#include "apps/xdrive/page/readings.hpp"
#include <stdio.h>

namespace xdrive {
class Control {
public:
    enum { deadline_ms = 5000, confirm_from_ms = 1000, confirm_to_ms = 10000, hint_ms = 15000 };

    Control() : armed_(0), hinted_(0), hint_(""), wanted_(false), start_(false), busy_(false),
                cancelled_(false), kind_(none), id_(), until_(), args_(), claimed_(unclear),
                doubt_(unclear) {}

    bool busy() const { return start_ || busy_; }
    bool armed() const { return armed_ != 0; }
    // a change nobody could confirm stays in doubt below any answer to a later press, until the readings settle it
    const char* hint() const { return *hint_ || doubt_ == unclear ? hint_ : outcomeText("unconfirmed", true); }
    // the hint says why nothing changed, not that nothing had to
    bool refused() const { return kind_ == refusal || kind_ == waiting; }

    void reset() { *this = Control(); }

    void tick(uint64_t now) {
        if (expired(now)) armed_ = 0;
        if (hinted_ && now - hinted_ > hint_ms) say("", 0);
    }

    // moving: a road speed above zero; a second press on Off counts only after a moment, so one press is never two
    // settled: the readings had the time to come; returns what came of the press, for the log
    const char* press(bool on, const Readings& car, bool moving, bool settled, uint64_t now) {
        if (busy()) {
            // On takes back an Off that has not left yet
            if (on && !wanted_) cancel();
            return on && !wanted_ ? "cancels off" : "ignored";
        }
        const uint64_t armed = expired(now) ? 0 : armed_;
        armed_ = 0;
        if (!car.supported()) {
            // the headline already tells that a car is not supported; the short word beside the split screen does not
            const bool ended = car.ruledOut() || car.unidentifiable();
            say(car.ruledOut() ? "" : ended || settled ? "A control unit did not answer." :
                "Wait for the check to finish.", now, ended ? refusal : waiting);
            return "not supported";
        }
        if (moving) return say("Stop the car first.", now, refusal), "car moves";
        if (car.drive() == (on ? all_wheels : rear_wheels)) {
            claimed_ = car.drive();
            say(outcomeText("already", on), now, claim);
            return "already";
        }
        if (!on && (!armed || now - armed < confirm_from_ms)) {
            armed_ = armed ? armed : now;
            say("", 0);
            return armed ? "too soon" : "asks again";
        }
        wanted_ = on;
        start_ = true;
        cancelled_ = false;
        snprintf(id_, sizeof id_, "%llu", static_cast<unsigned long long>(now));
        snprintf(until_, sizeof until_, "%llu", static_cast<unsigned long long>(now + deadline_ms));
        say("", 0);
        return "accepted";
    }

    // the car moves or the driver changed their mind; it holds for this change, also when the car stands again
    void cancel() { cancelled_ = cancelled_ || busy(); }
    bool cancelled() const { return cancelled_; }

    // a state that changes under the driver's hand asks for a new decision
    void disarm() { armed_ = 0; }
    // A hint goes when the readings overtake it. settled: they had the time to come.
    void check(const Readings& car, bool settled) {
        if (car.complete() && car.drive() == doubt_) doubt_ = unclear;
        if ((kind_ == waiting && (car.identified() || car.ruledOut() || car.unidentifiable())) ||
            (kind_ == claim && (car.complete() ? car.drive() != claimed_ : settled))) say("", 0);
    }

    // the arguments of the run a press asked for, once
    const char* const* task(const char* program) {
        if (!start_) return 0;
        start_ = false;
        busy_ = true;
        args_[0] = program;
        args_[1] = wanted_ ? "on" : "off";
        args_[2] = until_;
        args_[3] = id_;
        args_[4] = 0;
        return args_;
    }

    // path: where the outcome is, or null when the program did not run
    const char* ended(const char* path, uint64_t now) {
        static char outcome[40];
        if (path) readOutcome(path, id_, outcome, sizeof outcome);
        else strcpy(outcome, cancelled_ ? "cancelled" : "busy");
        busy_ = cancelled_ = false;
        claimed_ = wanted_ ? all_wheels : rear_wheels;
        const char* text = outcomeText(outcome, wanted_);
        if (!strcmp(outcome, "unconfirmed") || !strcmp(outcome, "none")) {
            doubt_ = claimed_;
            text = "";
        } else if (!strcmp(outcome, "done")) {
            doubt_ = unclear;
        }
        say(text, now, !*text ? none : !strcmp(outcome, "already") ? claim : refusal);
        return outcome;
    }

private:
    bool expired(uint64_t now) const { return armed_ && now - armed_ > confirm_to_ms; }

    enum Kind { none, claim, refusal, waiting };

    void say(const char* text, uint64_t now, Kind kind = none) {
        kind_ = kind;
        hint_ = text;
        hinted_ = now;
    }

    uint64_t armed_, hinted_;
    const char* hint_;
    bool wanted_, start_, busy_, cancelled_;
    Kind kind_;
    char id_[24], until_[24];
    const char* args_[5];
    Drive claimed_, doubt_;
};
}
#endif
