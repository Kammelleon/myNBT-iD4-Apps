// SPDX-License-Identifier: GPL-3.0-only
// the battery and its charging: the engine control unit's sensor and iDrive's own charge
#ifndef APPS_BATTERY_PAGE_BATTERY_PAGE_HPP
#define APPS_BATTERY_PAGE_BATTERY_PAGE_HPP
#include "apps/battery/battery/battery.hpp"
#include "apps/battery/home.h"
#include "apps/battery/style.hpp"
#include "platform/sport-page/sport-page.hpp"
#include "platform/sport-page/styled_screen.hpp"

namespace sport_page {
class BatteryPage : public StyledScreen<Models> {
public:
    enum { log_ms = 30000 };

    BatteryPage() : loaded_(false), units_(units::metric_units()), seen_(0), logged_ms_(0), state_(-1) {}

    unsigned readings() const { return 0; }
    void units(const units::Choice& choice) { units_ = choice; }
    const Feed* feed(unsigned i) const {
        static const Feed charge = {"sensors.battery", 1000, 2000, true};
        return i ? 0 : &charge;
    }

    void enter() {
        readings_.reset();
        seen_ = 0;
        logged_ms_ = 0;
        state_ = -1;
        loaded_ = sport::readChannels(BATTERY_CHANNELS, scales_, battery::channels);
        absent();
    }

    // the install's channels file; for tests and enter()
    void useChannels(const sport::ChannelScale* scales) {
        for (unsigned i = 0; i < battery::channels; ++i) scales_[i] = scales[i];
        loaded_ = true;
        absent();
    }

    // iDrive gives 255 when it knows no charge; the page then keeps the last one
    void deliver(unsigned, const char* text, uint64_t ms) {
        int64_t read = 0;
        const bool good = text && cds::thousandths(text, "battery", 0, read) && read >= 0 && read <= 100000;
        readings_.charge(int((read + 500) / 1000), good, ms);
    }

    unsigned wantedDids(uint64_t now) const { return loaded_ ? readings_.asks(now) : 0; }

    void didRefused(unsigned i) {
        if (i >= battery::channels) return;
        readings_.refuse(i);
        char line[32];
        snprintf(line, sizeof line, "DID %04X refused", scales_[i].did);
        note(line);
    }

    void didReply(unsigned i, unsigned raw, uint64_t ms) {
        if (!loaded_ || i >= battery::channels) return;
        const bool good = readings_.reply(i, scales_[i], raw, ms);
        if (!(seen_ & (1u << i))) {
            char line[64];
            snprintf(line, sizeof line, "DID %04X raw=%u%s", scales_[i].did, raw, good ? "" : " rejected");
            note(line);
        }
        seen_ |= 1u << i;
        if (i == battery::current) record(ms);
    }

    void expire(uint64_t now) { readings_.expire(now); }
    void select(const SportData&, unsigned* ids) { render(view(), ids); }
    void blank(unsigned* ids) { render(battery::View(), ids); }

    battery::View view() const {
        battery::View v = readings_.view();
        if (!loaded_) v.state = battery::View::unset;
        return v;
    }

private:
    // a value that the engine's table lacks is never asked
    void absent() {
        bool any = false;
        for (unsigned i = 0; loaded_ && i < battery::channels; ++i) {
            if (!scales_[i].present) readings_.refuse(i);
            any = any || scales_[i].present;
        }
        loaded_ = any;
    }

    // what the page shows as it changes and every half minute, to compare with a tester afterwards
    void record(uint64_t ms) {
        const battery::View v = readings_.view();
        if (v.state == state_ && recent(ms, logged_ms_, log_ms)) return;
        logged_ms_ = ms;
        state_ = v.state;
        char line[128];
        snprintf(line, sizeof line, "state=%d dV=%d dA=%d dC=%d alternator=%d wanted_dV=%d percent=%d drain_min=%d",
                 state_, v.volts.number, v.amps.number, v.celsius.number, v.alternator.number, v.wanted.number,
                 v.percent.valid && !v.old ? v.percent.number : -1, v.drain.valid ? v.drain.number : -1);
        note(line);
    }

    void render(const battery::View& v, unsigned* ids) {
        Models set;
        set.select(v, units_);
        show(set, ids);
    }

    bool loaded_;
    units::Choice units_;
    unsigned seen_;
    uint64_t logged_ms_;
    int state_;
    sport::ChannelScale scales_[battery::channels];
    battery::Readings readings_;
};
}
#endif
