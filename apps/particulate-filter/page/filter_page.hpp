// SPDX-License-Identifier: GPL-3.0-only
// the diesel particulate filter: the engine control unit's own readings, counters and words
#ifndef APPS_PARTICULATE_FILTER_PAGE_FILTER_PAGE_HPP
#define APPS_PARTICULATE_FILTER_PAGE_FILTER_PAGE_HPP
#include "apps/particulate-filter/filter/filter.hpp"
#include "apps/particulate-filter/home.h"
#include "apps/particulate-filter/page/request.hpp"
#include "apps/particulate-filter/ram_files.h"
#include "apps/particulate-filter/style.hpp"
#include "platform/sport-page/sport-page.hpp"
#include "platform/sport-page/styled_screen.hpp"

namespace sport_page {
class FilterPage : public StyledScreen<Models> {
public:
    enum { log_ms = 30000 };

    FilterPage() : loaded_(false), units_(units::metric_units()), seen_(0), logged_ms_(0), word_(0), state_(-1) {}

    unsigned readings() const { return 0; }
    void units(const units::Choice& choice) { units_ = choice; }

    void enter() {
        readings_.reset();
        seen_ = 0;
        logged_ms_ = 0;
        state_ = -1;
        request_.reset();
        loaded_ = sport::readChannels(FILTER_CHANNELS, scales_, particulate::channels);
        absent();
    }

    // the install's channels file; for tests and enter()
    void useChannels(const sport::ChannelScale* scales) {
        for (unsigned i = 0; i < particulate::channels; ++i) scales_[i] = scales[i];
        loaded_ = true;
        absent();
    }

    unsigned wantedDids(uint64_t now) const { return loaded_ ? readings_.wanted(now) : 0; }

    void didRefused(unsigned i) {
        if (i >= particulate::channels) return;
        readings_.refuse(i);
        char line[32];
        snprintf(line, sizeof line, "DID %04X refused", scales_[i].did);
        note(line);
    }

    void didReply(unsigned i, unsigned raw, uint64_t ms) {
        if (!loaded_ || i >= particulate::channels) return;
        const bool good = readings_.reply(i, scales_[i], raw, ms);
        if (!(seen_ & (1u << i))) {
            char line[64];
            snprintf(line, sizeof line, "DID %04X raw=%u%s", scales_[i].did, raw, good ? "" : " rejected");
            note(line);
        }
        seen_ |= 1u << i;
        if (i == particulate::lock || i == particulate::mode) record(ms);
    }

    void expire(uint64_t now) {
        readings_.expire(now);
        request_.tick(now);
    }

    // the button, then the popups' Cancel, Request and OK
    unsigned firstPress() const { return 741; }
    unsigned presses() const { return 4; }
    void press(unsigned i, uint64_t ms) {
        if (i == 0) request_.press(view().burning(), ms);
        else if (i == 2) request_.confirm(ms);
        else request_.closed(i == 1 ? particulate::ask_popup : particulate::reason_popup);
        note(i == 0 ? "request pressed" : i == 2 ? "request confirmed" : "popup button");
    }
    unsigned firstPopup() const { return 750; }
    unsigned popups() const { return 3; }
    unsigned popup() const { return request_.popup(); }
    unsigned firstButton(unsigned i) const { return i == 0 ? 756 : 0; }
    void popupReady(unsigned i, uint64_t ms) { request_.ready(static_cast<particulate::Popup>(i + 1), ms); }
    void popupClosed(unsigned i) { request_.closed(static_cast<particulate::Popup>(i + 1)); }
    // the wait's title, the reason's title and the reason
    unsigned firstText() const { return 700; }
    unsigned texts() const { return 3; }
    const char* text(unsigned i) const { return i == 0 ? "Please wait" : i == 1 ? "Regeneration" : request_.answer(); }
    const char* const* task(uint64_t) { return request_.task(FILTER_HOME "/nbt_dpfreq"); }
    void taskStarts(uint64_t ms) { request_.launches(ms); }
    bool cancelTask() const { return request_.cancelled(); }
    void taskTimedOut(uint64_t ms) { taskEnded(ms, true); }
    void taskEnded(uint64_t ms, bool ran) { note(request_.ended(RAM3_FILTER_OUTCOME, ran, ms)); }
    void select(const SportData&, unsigned* ids) { render(view(), ids); }
    void blank(unsigned* ids) { render(particulate::View(), ids); }

    particulate::View view() const {
        if (loaded_) return readings_.view();
        particulate::View v = particulate::View();
        v.state = particulate::View::unset;
        return v;
    }

private:
    // a value that the engine's table lacks is never asked; a petrol engine's table lacks them all
    void absent() {
        bool any = false;
        for (unsigned i = 0; loaded_ && i < particulate::channels; ++i) {
            if (!scales_[i].present) readings_.refuse(i);
            any = any || scales_[i].present;
        }
        loaded_ = any;
    }

    // the unit's words as they change and every half minute, to compare with a tester afterwards
    void record(uint64_t ms) {
        const particulate::View v = readings_.view();
        const unsigned word = readings_.word(particulate::mode);
        const bool changed = word != word_ || int(v.state) != state_;
        if (!changed && recent(ms, logged_ms_, log_ms)) return;
        logged_ms_ = ms;
        word_ = word;
        state_ = v.state;
        char line[160];
        const int size = snprintf(line, sizeof line, "state=%d mode=%08X lock=%u since_m=%u s=%u%s", state_, word,
                                  readings_.word(particulate::lock), readings_.word(particulate::distance), v.seconds,
                                  v.whole ? " whole" : "");
        snprintf(line + size, sizeof line - size, " exhaust=%d soot_dg=%d drop=%d count=%d", v.exhaust_c.number,
                 v.soot_dg.number, v.drop_mbar.number, v.count.number);
        note(line);
    }

    void render(const particulate::View& v, unsigned* ids) {
        Models set;
        set.select(v, units_);
        show(set, ids);
    }

    bool loaded_;
    units::Choice units_;
    unsigned seen_;
    uint64_t logged_ms_;
    unsigned word_;
    int state_;
    sport::ChannelScale scales_[particulate::channels];
    particulate::Readings readings_;
    particulate::Request request_;
};
}
#endif
