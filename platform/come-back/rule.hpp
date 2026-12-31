// SPDX-License-Identifier: GPL-3.0-only
// when a page that lost the screen to the parking picture may ask for it again, from what iDrive and the car report
#ifndef PLATFORM_COME_BACK_RULE_HPP
#define PLATFORM_COME_BACK_RULE_HPP
#include <stdint.h>

namespace come_back {

class Rule {
public:
    enum { reverse_gear = 2, parking_on = 1 };
    // the picture and the gear do not come at the same time; iDrive has the first chance to give the page back
    enum { together_ms = 2000, settle_ms = 700, retry_ms = 2000, patience_ms = 5000, longest_ms = 600000 };
    // iDrive may still be busy with the picture at the first request
    enum { requests = 2 };

    Rule() : focused_(false), visible_(false), reverse_(false), parking_(false), waiting_(false),
             lost_(0), began_(0), ended_(0), beside_(0), asked_(0) {}

    void focus(bool on, uint64_t now) {
        // a page that got the focus back is done with this parking: the next loss is the driver's own
        if (on) waiting_ = false, lost_ = began_ = 0;
        if (!on && focused_) {
            lost_ = now;
            join(now);
        }
        focused_ = on;
        watch(now);
    }

    // beside the menu iDrive shows a page that has no focus
    void visible(bool on, uint64_t now) {
        visible_ = on;
        watch(now);
    }

    void gear(int value, uint64_t now) { signal(reverse_, value == reverse_gear, now); }
    void parking(int value, uint64_t now) { signal(parking_, value == parking_on, now); }

    // the picture is gone and iDrive shows the page beside its menu, where the driver would have to press
    bool due(uint64_t now) {
        if (!pending(now) || !beside_ || now - beside_ < (asked_ ? retry_ms : settle_ms)) return false;
        beside_ = now;
        if (++asked_ == requests) waiting_ = false;
        return true;
    }

    // whether it is worth asking again a little later
    bool pending(uint64_t now) {
        if (waiting_ && (now - lost_ > longest_ms || (ended_ && now - ended_ > patience_ms))) waiting_ = false;
        return waiting_ && ended_;
    }

private:
    bool active() const { return reverse_ || parking_; }

    void signal(bool& which, bool on, uint64_t now) {
        const bool before = active();
        which = on;
        if (!before && active()) {
            began_ = now;
            ended_ = 0;
            asked_ = 0;
            join(now);
        }
        if (before && !active()) ended_ = now;
        watch(now);
    }

    // only a page that went away together with the start of parking counts; one that was left before or later does not
    void join(uint64_t now) {
        if (began_ && lost_ && !ended_ && now - lost_ <= together_ms && now - began_ <= together_ms) waiting_ = true;
    }

    void watch(uint64_t now) {
        const bool there = waiting_ && ended_ && visible_ && !focused_;
        if (!there) beside_ = 0;
        else if (!beside_) beside_ = now;
    }

    bool focused_, visible_, reverse_, parking_, waiting_;
    uint64_t lost_, began_, ended_, beside_;
    unsigned asked_;
};

}
#endif
