// SPDX-License-Identifier: GPL-3.0-only
// the driven axles over the NBT's own car render, with xDrive On and Off and the drive in native iDrive
#ifndef APPS_XDRIVE_PAGE_STATUS_HPP
#define APPS_XDRIVE_PAGE_STATUS_HPP
#include "apps/xdrive/page/control.hpp"
#include "apps/xdrive/ram_files.h"
#include "platform/sport-page/screen.hpp"

namespace sport_page {
void reportXDrive(const xdrive::Readings& data);
void reportSwitch(const char* event, const char* detail);
extern const char* const switch_program;

class XDrive : public Screen {
public:
    XDrive() : now_(0), entered_(0), moved_(0), moving_(false), text_(), tick_() {}
    unsigned first() const { return 200; }
    unsigned count() const { return 1; }
    unsigned firstText() const { return 220; }
    unsigned texts() const { return 3; }
    const char* text(unsigned i) const { return text_[i % 3]; }
    unsigned firstTick() const { return 230; }
    unsigned ticks() const { return 2; }
    bool tick(unsigned i) const { return tick_[i % 2]; }
    unsigned readings() const { return SPORT_RPM | SPORT_KMH; }
    void enter() {
        data_ = previous_ = xdrive::Readings();
        control_.reset();
        entered_ = moved_ = 0;
        moving_ = false;
    }
    void expire(uint64_t ms) {
        now_ = ms;
        if (!entered_) entered_ = ms;
        data_.expire(ms);
        control_.tick(ms);
    }
    unsigned wantedDids(uint64_t) const { return data_.wanted(); }
    void didReply(unsigned i, unsigned raw, uint64_t ms) { data_.accept(i, raw, ms); }
    void didRefused(unsigned i) { data_.reject(i); }

    unsigned firstPress() const { return 40; }
    unsigned presses() const { return 2; }
    void press(unsigned i, uint64_t ms) {
        data_.expire(ms);
        reportSwitch(i == 0 ? "press on" : "press off", control_.press(i == 0, data_, moving_, ms));
    }
    const char* const* task(uint64_t) { return control_.task(switch_program); }
    void moves(uint64_t ms) {
        moved_ = ms;
        moving_ = true;
        control_.disarm();
        control_.cancel();
    }
    bool cancelTask() const { return control_.cancelled(); }
    void taskEnded(uint64_t ms, bool ran) {
        reportSwitch("outcome", control_.ended(ran ? RAM3_XDRIVE_OUTCOME : 0, ms));
        // what was read before the change says nothing about now
        data_ = previous_ = xdrive::Readings();
        entered_ = ms;
    }

    void select(const SportData& live, unsigned* ids) {
        moving_ = ((live.valid & SPORT_KMH) && live.kmh > 0) || (moved_ && now_ - moved_ < rolls_ms);
        const bool changed = previous_.drive() != data_.drive();
        if (changed || moving_) control_.disarm();
        // after a run the first readings only fill in what the outcome already says
        if (changed && previous_.complete()) control_.forgetAlready();
        draw(live, ids);
        if (previous_.present != data_.present || previous_.refused != data_.refused ||
            previous_.value[xdrive::Function] != data_.value[xdrive::Function] ||
            previous_.request() != data_.request() || previous_.source() != data_.source()) reportXDrive(data_);
        previous_ = data_;
    }
    void blank(unsigned* ids) {
        ids[0] = 55000;
        text_[0] = "No xDrive data.";
        text_[1] = text_[2] = "";
        tick_[0] = tick_[1] = false;
    }

private:
    enum { checking_ms = 6000, rolls_ms = 2000 };

    const char* headline(const SportData& live) const {
        using namespace xdrive;
        const bool rpm = (live.valid & SPORT_RPM) != 0;
        if (control_.busy()) return "Switching...";
        if (control_.armed()) return "Press Off again.";
        if (data_.identified() && !data_.supported()) return "Not supported in this car.";
        if (!data_.complete()) return now_ - entered_ < checking_ms ? "Checking..." : "No xDrive data.";
        switch (data_.drive()) {
            case all_wheels: return "All-wheel drive.";
            case rear_wheels: return "Rear-wheel drive.";
            case standby: return rpm && live.rpm ? "State not confirmed." : "Start the engine.";
            case fallback: return rpm && !live.rpm ? "Start the engine." : "Transfer case fallback.";
            default: return "State not confirmed.";
        }
    }

    // beside the split screen, where only a short word fits
    const char* brief(xdrive::Drive drive) const {
        if (control_.busy()) return "Switching";
        if (control_.armed()) return "Press again";
        if (control_.refused()) return "Not now";
        return drive == xdrive::all_wheels ? "AWD" : drive == xdrive::rear_wheels ? "RWD" : "";
    }

    void draw(const SportData& live, unsigned* ids) {
        using namespace xdrive;
        const Drive drive = data_.drive();
        ids[0] = drive == all_wheels ? 55002 : drive == rear_wheels ? 55001 : 55000;
        text_[0] = headline(live);
        text_[1] = control_.busy() ? "Stay in P." : control_.hint();
        text_[2] = brief(drive);
        for (unsigned i = 0; i < 2; ++i) tick_[i] = data_.has(Function) && data_.value[Function] == 1 - i;
    }

    xdrive::Readings data_, previous_;
    xdrive::Control control_;
    uint64_t now_, entered_, moved_;
    bool moving_;
    const char* text_[3];
    bool tick_[2];
};
}
#endif
