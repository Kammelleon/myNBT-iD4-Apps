// SPDX-License-Identifier: GPL-3.0-only
// the driver's presses on On and Off, the question before Off, the one run of nbt_xdrive and what came of it
#ifndef APPS_XDRIVE_PAGE_CONTROL_HPP
#define APPS_XDRIVE_PAGE_CONTROL_HPP
#include "apps/xdrive/page/outcomes.hpp"
#include "apps/xdrive/page/readings.hpp"
#include <stdio.h>

namespace xdrive {
// the page's popups in the order of its description, counted from 1
enum Popup { no_popup, ask_popup, wait_popup, reason_popup };

class Control {
public:
    enum { deadline_ms = 5000, question_ms = 120000, ready_ms = 500, reason_ms = 15000 };

    Control() : asked_(0), ready_(0), answered_(0), answer_(""), wanted_(false), start_(false), busy_(false),
                settling_(false), cancelled_(false), hidden_(false), unsettled_(false), id_(), until_(), args_(),
                doubt_(unclear) {}

    // from the decision until the readings show what became of it
    bool waiting() const { return start_ || busy_ || settling_; }
    // the wait went away before its end, and the change may have left already
    bool open() const { return waiting() && hidden_; }
    bool wanted() const { return wanted_; }
    const char* answer() const { return answer_; }
    // a change nobody could confirm stays in doubt until the readings settle it; unsettled: the answer says so
    bool doubt() const { return doubt_ != unclear; }
    bool unsettled() const { return unsettled_; }
    Popup popup() const {
        if (waiting()) return hidden_ ? no_popup : wait_popup;
        return asked_ ? ask_popup : *answer_ ? reason_popup : no_popup;
    }

    void reset() { *this = Control(); }

    void tick(uint64_t now) {
        if (asked_ && now - asked_ >= question_ms) asked_ = 0;
        if (*answer_ && now - answered_ > reason_ms) answer_ = "";
    }

    // moving: a road speed above zero; settled: the readings had the time to come
    // returns what came of the press, for the log
    const char* press(bool on, const Readings& car, bool moving, bool settled, uint64_t now) {
        if (waiting()) return "ignored";
        asked_ = 0;
        if (!car.supported()) {
            const bool ended = car.ruledOut() || car.unidentifiable();
            say(car.ruledOut() ? "Not supported in this car." : ended || settled ? "No answer from the car." :
                "Still checking the car.", now);
            return "not supported";
        }
        if (moving) return say("Stop the car first.", now), "car moves";
        if (car.drive() == (on ? all_wheels : rear_wheels)) return "already";
        answer_ = "";
        if (on) return start(true, now);
        asked_ = now;
        ready_ = 0;
        return "asks";
    }

    const char* confirm(uint64_t now) {
        tick(now);
        if (!asked_) return "no question open";
        // until the knob stands on Cancel a press can meet the place it had the last time
        if (!ready_ || now < ready_ + ready_ms) return "too soon";
        asked_ = 0;
        return start(false, now);
    }

    // the driver's No, a car that moves or a state that needs no question any more
    void withdraw() { asked_ = 0; }
    void dismiss() { answer_ = ""; }
    void ready(Popup popup, uint64_t now) { if (popup == ask_popup) ready_ = now; }
    void closed(Popup popup) {
        if (popup == reason_popup) return dismiss();
        withdraw();
        // With the menu key the page goes next, so nothing may be sent any more. The question can still be open then.
        hidden_ = waiting();
        cancel();
    }

    // the car moves or the wait was closed; it holds for this change, also when the car stands again
    void cancel() { cancelled_ = cancelled_ || start_ || busy_; }
    bool cancelled() const { return cancelled_; }

    // settled: the readings had the time to come
    void check(const Readings& car, bool settled) {
        if (car.complete() && car.drive() == doubt_) doubt_ = unclear;
        if (unsettled_ && !doubt()) dismiss();
        if (car.drive() == rear_wheels) withdraw();
        if (car.complete() || settled) settling_ = false;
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
        settling_ = succeeded(outcome);
        if (settling_) {
            doubt_ = unclear;
            return outcome;
        }
        hidden_ = false;
        say(outcomeText(outcome), now);
        unsettled_ = unclearEnd(outcome);
        if (unsettled_) doubt_ = wanted_ ? all_wheels : rear_wheels;
        return outcome;
    }

private:
    const char* start(bool on, uint64_t now) {
        wanted_ = on;
        start_ = true;
        cancelled_ = hidden_ = false;
        snprintf(id_, sizeof id_, "%llu", static_cast<unsigned long long>(now));
        snprintf(until_, sizeof until_, "%llu", static_cast<unsigned long long>(now + deadline_ms));
        return "accepted";
    }

    void say(const char* text, uint64_t now) {
        answer_ = text;
        answered_ = now;
        unsettled_ = false;
    }

    uint64_t asked_, ready_, answered_;
    const char* answer_;
    bool wanted_, start_, busy_, settling_, cancelled_, hidden_, unsettled_;
    char id_[24], until_[24];
    const char* args_[5];
    Drive doubt_;
};
}
#endif
