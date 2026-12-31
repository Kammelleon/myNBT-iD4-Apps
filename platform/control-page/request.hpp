// SPDX-License-Identifier: GPL-3.0-only
// one press and the outcome its program leaves
#ifndef PLATFORM_CONTROL_PAGE_REQUEST_HPP
#define PLATFORM_CONTROL_PAGE_REQUEST_HPP
#include "platform/control-page/look.hpp"
#include "platform/control-page/outcome.hpp"
#include <stdio.h>
#include <string.h>

namespace control_page {
class Request {
public:
    enum { send_ms = 6000 };

    Request() : look_(0) { clear(); }
    explicit Request(const Look& look) : look_(&look) { clear(); }

    // reads which setting is active and sends nothing
    void look(uint64_t now) {
        if (busy()) return;
        chosen_ = 0;
        begin(now);
    }
    bool looking() const { return busy() && !chosen_; }
    bool isActive(const Button& button) const {
        return active_ >= 0 && active_ == engine_control::settingOf(engine_control::find(button.command, 0));
    }
    // there is nothing to choose between
    bool single(const Button& button) const { return button.marked && active_ == none; }

    bool busy() const { return start_ || running_; }
    const char* message() const { return busy() && (!told_ || (release_ && !over_)) ? "Sending..." : message_; }
    int picture() const { return picture_; }
    // the button that the message is about, null before the first press
    const Button* chosen() const { return chosen_; }
    const char* outcome() const { return outcome_; }
    // a request that is repeated has no end of its own
    bool lasts() const { return told_ && held(); }

    const char* press(const Button& button, uint64_t now) {
        if (busy()) {
            // the button that ends what is running, also before it has begun
            if (!held() || strcmp(command()->release, button.command)) return "busy";
            release_ = &button;
            cancelled_ = true;
            return "released";
        }
        if (single(button)) return "no choice";
        chosen_ = &button;
        begin(now);
        return "accepted";
    }

    // a car that starts to roll takes back what is only for standing still
    void moves() {
        if (busy() && !told_ && command() && command()->standing) cancelled_ = true;
    }

    const char* const* task() {
        if (!start_) return 0;
        start_ = false;
        running_ = true;
        args_[0] = look_->program;
        args_[1] = chosen_ ? chosen_->command : "look";
        args_[2] = until_;
        args_[3] = id_;
        args_[4] = 0;
        return args_;
    }
    // the time to send runs from here, not from the press: the reader can hold the tunnel for seconds
    void launches(uint64_t now) { snprintf(until_, sizeof until_, "%llu", (unsigned long long)(now + send_ms)); }
    bool cancelled() const { return cancelled_; }

    // true when the program has left its outcome, and once more when it has given the control back
    bool outcomeCame() {
        char now[sizeof outcome_];
        if (!running_ || over_ || (told_ && !held())) return false;
        if (!readOutcome(engine_control::app.outcome, id_, now, sizeof now)) return false;
        if (told_ && !strcmp(now, outcome_)) return false;
        strcpy(outcome_, now);
        tell();
        return true;
    }

    // the program leaves a second outcome when it has given the control back
    const char* ended(bool ran) {
        const bool left = running_ && readOutcome(engine_control::app.outcome, id_, outcome_, sizeof outcome_);
        // a program that ran and left nothing may have sent it
        if (!left && !told_) strcpy(outcome_, ran ? "unconfirmed" : cancelled_ ? "cancelled" : "busy");
        if (held() && !strcmp(outcome_, "done")) strcpy(outcome_, "unreleased");
        tell();
        running_ = start_ = cancelled_ = false, release_ = 0;
        return outcome_;
    }

private:
    enum { unknown = -1, none = -2 };

    void begin(uint64_t now) {
        start_ = true;
        told_ = over_ = cancelled_ = false;
        release_ = 0, message_ = "";
        snprintf(id_, sizeof id_, "%llu", static_cast<unsigned long long>(now));
        launches(now);
    }
    void clear() {
        chosen_ = release_ = 0;
        start_ = running_ = told_ = over_ = cancelled_ = false;
        picture_ = 0, active_ = unknown;
        message_ = "";
        outcome_[0] = id_[0] = until_[0] = 0;
    }
    const engine_control::Command* command() const { return chosen_ ? engine_control::find(chosen_->command, 0) : 0; }
    bool held() const { return command() && command()->release; }

    void accept(const Button& taken) {
        message_ = taken.accepted;
        if (taken.picture >= 0) picture_ = taken.picture;
    }
    // "is-<n>" or "is-none"; a change without one leaves it open which setting is active
    bool learn() {
        const bool is = !strncmp(outcome_, "is-", 3), one = is && outcome_[3] >= '0' && outcome_[3] <= '9';
        if (is) active_ = one ? outcome_[3] - '0' : int(none);
        const bool open = !strcmp(outcome_, "done") || !strcmp(outcome_, "unconfirmed") ||
                          !strcmp(outcome_, "no-answer");
        if (!is && (!chosen_ || (chosen_->marked && open))) active_ = unknown;
        if (chosen_ && is) message_ = isActive(*chosen_) ? chosen_->is_active : look_->kept;
        return is || !chosen_;
    }
    void tell() {
        told_ = true;
        if (learn()) return;
        const bool released = !strcmp(outcome_, "released");
        over_ = released || !strcmp(outcome_, "unreleased");
        if (!strcmp(outcome_, "done")) return accept(*chosen_);
        if (released && release_) return accept(*release_);
        message_ = released ? "The car took the control back." : reason(outcome_, *look_);
        if (over_) picture_ = 0;
    }

    const Look* look_;
    const Button *chosen_, *release_;  // release_: the button that ended the chosen one
    bool start_, running_, told_, over_, cancelled_;
    int picture_, active_;
    const char* message_;
    char outcome_[40], id_[24], until_[24];
    const char* args_[5];
};
}
#endif
