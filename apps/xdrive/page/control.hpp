// SPDX-License-Identifier: GPL-3.0-only
// the driver's presses on On and Off, the question before Off, the one run of nbt_xdrive and what came of it
#ifndef APPS_XDRIVE_PAGE_CONTROL_HPP
#define APPS_XDRIVE_PAGE_CONTROL_HPP
#include "apps/xdrive/page/outcomes.hpp"
#include "apps/xdrive/page/readings.hpp"
#include <stdio.h>

namespace xdrive {
class Control {
public:
    enum { deadline_ms = 5000, question_ms = 120000, ready_ms = 500, reason_ms = 15000 };
    Control() : asked_(0), ready_(0), answered_(0), answer_(""), verb_(""), start_(false), busy_(false),
                settling_(false), cancelled_(false), hidden_(false), unsettled_(false), doubt_(false), again_(false),
                id_(), until_(), args_() {}

    bool waiting() const { return start_ || busy_ || settling_; }
    bool wanted() const { return !strcmp(verb_, "on"); }
    bool checking() const { return !strcmp(verb_, "check"); }
    const char* answer() const { return answer_; }
    // a change nobody could confirm stays in doubt until the readings settle it; unsettled: the answer says so
    bool doubt() const { return doubt_; }
    void interrupted() { doubt_ = doubt_ || !checking(); }
    bool unsettled() const { return unsettled_; }
    Popup popup() const {
        if (waiting()) return hidden_ ? no_popup : wait_popup;
        return asked_ ? ask_popup : *answer_ ? reason_popup : no_popup;
    }

    void reset() {
        Control next;
        next.doubt_ = next.unsettled_ = doubt_;
        *this = next;
    }
    void tick(uint64_t now) {
        if (asked_ && now - asked_ >= question_ms) asked_ = 0;
        if (*answer_ && now - answered_ > reason_ms) answer_ = "";
    }

    // moving: a road speed above zero; settled: the readings had the time to come
    const char* press(bool on, const Readings& car, bool moving, bool settled, uint64_t now) {
        if (waiting()) return "ignored";
        asked_ = 0;
        again_ = false;
        // DSC alone takes the car back to all-wheel drive, also when the transfer case is the silent one
        const bool back = on && settled && car.has(Dsc) && !car.ruledOut();
        // without a gearbox to ask for P the program only reads, for the log
        if (!on && car.gearless && !car.manual && settled && !moving) return start("check", now);
        if (!car.supported() && !back) return say(car.obstacle(settled), now), answer_;
        if (moving) return say("Stop the car first.", now), "car moves";
        if (car.drive() == (on ? all_wheels : rear_wheels)) return "already";
        if (car.unheld()) return say(car.unheld(), now), "car not held";
        answer_ = "";
        if (on) return start("on", now);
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
        return start("off", now);
    }
    void withdraw() { asked_ = 0; }
    void release(const char* why = "", uint64_t now = 0) { if (asked_ && *why) say(why, now); withdraw(); cancel(); }
    void dismiss() { answer_ = ""; unsettled_ = false; }
    void ready(Popup popup, uint64_t now) { if (popup == ask_popup) ready_ = now; }
    void closed(Popup popup) {
        if (popup == reason_popup) return dismiss();
        withdraw();
        // With the menu key the page goes next, so nothing may be sent any more. The question can still be open then.
        hidden_ = waiting();
        cancel();
    }
    void cancel() { cancelled_ = cancelled_ || start_ || busy_; }
    bool cancelled() const { return cancelled_; }

    void check(const Readings& car, bool settled) {
        const Drive drive = car.drive();
        if (drive == all_wheels || drive == rear_wheels) doubt_ = false;
        if (unsettled_ && !doubt()) dismiss();
        if (drive == rear_wheels) withdraw();
        if (car.complete() || settled) settling_ = false;
    }

    // manual: the program cannot ask such a car for P
    const char* const* task(const char* program, bool manual) {
        if (!start_) return 0;
        start_ = false;
        busy_ = true;
        const char* const args[] = {program, verb_, until_, id_, manual ? "manual" : NULL, NULL};
        memcpy(args_, args, sizeof args);
        return args_;
    }

    // the time to send runs from here, not from the press: the reader can hold the tunnel for seconds
    void launches(uint64_t now) { snprintf(until_, sizeof until_, "%llu", (unsigned long long)(now + deadline_ms)); }

    // a null path means the program never started
    const char* ended(const char* path, uint64_t now, bool automatic) {
        static char outcome[40];
        const bool skipped = !path && cancelled_;
        if (cancelled_ || !path) strcpy(outcome, cancelled_ ? "cancelled" : "busy");
        else readOutcome(path, id_, outcome, sizeof outcome);
        busy_ = cancelled_ = false;
        settling_ = succeeded(outcome);
        if (settling_) {
            doubt_ = false;
            return outcome;
        }
        // nothing was sent and the tunnel had its quiet time, so a new program asks once more
        if (!again_ && !strcmp(outcome, "no-answer")) return again_ = true, start(verb_, now), outcome;
        hidden_ = false;
        if (skipped) return outcome;
        const bool blames = checking() && (!strcmp(outcome, "checked") || !refusalReason(outcome));  // maybe a manual
        const char* reason = refusalReason(!blames ? outcome : automatic ? "checked" : "gearbox-answers");
        say(reason ? reason : "Change not confirmed.", now);
        unsettled_ = !reason;
        doubt_ = doubt_ || unsettled_;
        return outcome;
    }

private:
    const char* start(const char* verb, uint64_t now) {
        verb_ = verb;
        start_ = true;
        cancelled_ = hidden_ = false;
        snprintf(id_, sizeof id_, "%llu", static_cast<unsigned long long>(now));
        launches(now);
        return "accepted";
    }

    void say(const char* text, uint64_t now) {
        answer_ = text;
        answered_ = now;
        unsettled_ = false;
    }

    uint64_t asked_, ready_, answered_;
    const char *answer_, *verb_;
    bool start_, busy_, settling_, cancelled_, hidden_, unsettled_, doubt_, again_;
    char id_[24], until_[24];
    const char* args_[6];
};
}
#endif
