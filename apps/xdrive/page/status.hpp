// SPDX-License-Identifier: GPL-3.0-only
// the driven axles over the NBT's own car render, with xDrive On and Off and the drive in native iDrive
#ifndef APPS_XDRIVE_PAGE_STATUS_HPP
#define APPS_XDRIVE_PAGE_STATUS_HPP
#include "apps/xdrive/page/control.hpp"
#include "apps/xdrive/page/feeds.hpp"
#include "apps/xdrive/page/headline.hpp"
#include "apps/xdrive/ram_files.h"
#include "platform/sport-page/screen.hpp"

namespace sport_page {
void reportXDrive(const xdrive::Readings& data, const char* gearbox);
void reportSwitch(const char* event, const char* detail);
extern const char* const switch_program;

class XDrive : public Screen {
public:
    XDrive() : now_(0), entered_(0), moved_(0), heldAt_(0), moving_(false), held_(xdrive::unclear), text_(), tick_() {}
    unsigned first() const { return 200; }
    unsigned count() const { return 1; }
    unsigned firstText() const { return 220; }
    unsigned texts() const { return 6; }
    const char* text(unsigned i) const { return text_[i % 6]; }
    unsigned firstTick() const { return 230; }
    unsigned ticks() const { return 2; }
    bool tick(unsigned i) const { return tick_[i % 2]; }
    unsigned readings() const { return SPORT_RPM | SPORT_KMH; }
    const Feed* feed(unsigned i) const { return xdrive::Feeds::feed(i); }
    void deliver(unsigned i, const char* text, uint64_t ms) { feeds_.deliver(i, text, ms); guard(ms); }
    void enter() {
        data_ = previous_ = xdrive::Readings(), feeds_.enter();
        control_.reset();
        entered_ = moved_ = 0;
        moving_ = false;
        held_ = xdrive::unclear;
    }
    void expire(uint64_t ms) {
        now_ = ms;
        if (!entered_) entered_ = ms;
        data_.expire(ms);
        data_.settle(ms);
        control_.tick(ms);
        guard(ms);
    }
    unsigned wantedDids(uint64_t) const { return data_.wanted(); }
    void didReply(unsigned i, unsigned raw, uint64_t ms) { data_.accept(i, raw, ms); }
    void didRefused(unsigned i) { data_.reject(i); }

    unsigned firstPress() const { return 40; }
    unsigned presses() const { return 5; }
    // On and Off, then the popups' Cancel, Switch off and OK
    void press(unsigned i, uint64_t ms) {
        data_.expire(ms), guard(ms);
        if (i < 2) {
            reportSwitch(i == 0 ? "press on" : "press off", control_.press(i == 0, data_, moving_, settled(ms), ms));
        } else if (i == 3) {
            reportSwitch("confirm", control_.confirm(ms));
        } else {
            control_.closed(i == 2 ? xdrive::ask_popup : xdrive::reason_popup);
            reportSwitch(i == 2 ? "press cancel" : "press ok", "closes");
        }
    }
    unsigned firstPopup() const { return 50; }
    unsigned popups() const { return 3; }
    unsigned popup() const { return control_.popup(); }
    unsigned firstButton(unsigned i) const { return i == 0 ? 56 : 0; }
    void popupReady(unsigned i, uint64_t ms) { control_.ready(static_cast<xdrive::Popup>(i + 1), ms); }
    void popupClosed(unsigned i) { control_.closed(static_cast<xdrive::Popup>(i + 1)); }
    const char* const* task(uint64_t) { return control_.task(switch_program, data_.manual); }
    void moves(uint64_t ms) {
        moved_ = ms;
        moving_ = true;
        control_.release();
    }
    void taskStarts(uint64_t ms) { control_.launches(ms); }
    bool cancelTask() const { return control_.cancelled(); }
    void taskInterrupted() { control_.interrupted(); }
    void taskTimedOut(uint64_t ms) { control_.cancel(); taskEnded(ms, true); }
    void taskEnded(uint64_t ms, bool ran) {
        reportSwitch("outcome", control_.ended(ran ? RAM3_XDRIVE_OUTCOME : 0, ms, feeds_.automatic()));
        // what was read before the change says nothing about now
        data_ = previous_ = xdrive::Readings(), guard(ms);
        entered_ = ms;
        held_ = xdrive::unclear;
    }
    void select(const SportData& live, unsigned* ids) {
        moving_ = ((live.valid & SPORT_KMH) && live.kmh > 0) || (moved_ && now_ - moved_ < rolls_ms);
        data_.engine_off = (live.valid & SPORT_RPM) && !live.rpm;
        if (moving_) control_.withdraw();
        control_.check(data_, settled(now_));
        draw(live, ids);
        if (data_.differs(previous_)) reportXDrive(data_, feeds_.gearbox());
        previous_ = data_;
    }
    void blank(unsigned* ids) {
        ids[0] = 55000;
        text_[0] = "No xDrive data.";
        for (unsigned i = 1; i < texts(); ++i) text_[i] = "";
        tick_[0] = tick_[1] = false;
    }

private:
    enum { checking_ms = 10000, rolls_ms = 2000, hold_ms = 10000 };  // hold: a missed answer and its quiet time
    bool settled(uint64_t ms) const { return ms - entered_ >= checking_ms; }

    // the kind of gearbox outlives a visit and a change; a manual car whose parking brake goes may not be switched
    void guard(uint64_t ms) {
        feeds_.tell(data_, ms);
        if (data_.unheld()) control_.release(data_.unheld(), ms);
    }

    void draw(const SportData& live, unsigned* ids) {
        using namespace xdrive;
        const bool open = control_.waiting(), doubt = control_.doubt();
        const Drive current = data_.drive();
        const unsigned expected = held_ == all_wheels ? 1u : 0u;
        if (!open && data_.complete()) {
            held_ = current == all_wheels || current == rear_wheels ? current : unclear;
            heldAt_ = data_.stamp[Function] > data_.stamp[Target] ? data_.stamp[Function] : data_.stamp[Target];
        } else if ((data_.has(Function) && data_.value[Function] != expected) ||
                   (data_.has(Target) && xdrive::drive(expected, data_.request()) != held_)) {
            held_ = unclear;
        }
        text_[3] = control_.checking() ? "Reading the car..." :
                   control_.wanted() ? "Switching xDrive on..." : "Switching xDrive off...";
        text_[4] = control_.unsettled() ? "xDrive" : "xDrive not changed";
        text_[5] = control_.answer();
        const bool hold = !open && !doubt && !data_.complete() && held_ != unclear && now_ - heldAt_ <= hold_ms;
        const Drive drive = open ? unclear : hold ? held_ : current;
        ids[0] = drive == all_wheels ? 55002 : drive == rear_wheels ? 55001 : 55000;
        const bool running = (live.valid & SPORT_RPM) && live.rpm;
        text_[0] = open ? "State not confirmed." :
                   headline(data_, running, drive, data_.complete() || hold, settled(now_));
        text_[1] = doubt ? "Change not confirmed." : "";
        text_[2] = doubt ? "Not confirmed" : drive == all_wheels ? "AWD" : drive == rear_wheels ? "RWD" : "";
        const unsigned fn = hold ? expected : data_.value[Function];
        const bool known = doubt ? drive == all_wheels || drive == rear_wheels : data_.complete() || hold;
        for (unsigned i = 0; i < 2; ++i) tick_[i] = !open && known && fn == 1 - i;
    }
    xdrive::Readings data_, previous_;
    xdrive::Control control_;
    xdrive::Feeds feeds_;
    uint64_t now_, entered_, moved_, heldAt_;
    bool moving_;
    xdrive::Drive held_;
    const char* text_[6];
    bool tick_[2];
};
}
#endif
