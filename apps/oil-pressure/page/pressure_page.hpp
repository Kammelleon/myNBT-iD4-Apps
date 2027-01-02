// SPDX-License-Identifier: GPL-3.0-only
// the engine oil pressure and its extremes since the page was opened; the page only reads
#ifndef APPS_OIL_PRESSURE_PAGE_PRESSURE_PAGE_HPP
#define APPS_OIL_PRESSURE_PAGE_PRESSURE_PAGE_HPP
#include "apps/oil-pressure/home.h"
#include "apps/oil-pressure/oil/oil.hpp"
#include "apps/oil-pressure/style.hpp"
#include "platform/sport-page/sport-page.hpp"
#include "platform/sport-page/styled_screen.hpp"

namespace sport_page {
class PressurePage : public StyledScreen<Models> {
public:
    enum { log_ms = 10000 };

    PressurePage() : units_(units::metric_units()), seen_(0), logged_ms_(0), raw_() {}

    unsigned readings() const { return SPORT_RPM | SPORT_OIL; }
    void units(const units::Choice& choice) { units_ = choice; }

    void enter() {
        seen_ = 0;
        logged_ms_ = 0;
        memset(raw_, 0, sizeof raw_);
        sport::ChannelScale scales[oil::channels];
        useChannels(sport::readChannels(OIL_PRESSURE_CHANNELS, scales, oil::channels) ? scales : 0);
    }

    // the install's channels file; for tests and enter()
    void useChannels(const sport::ChannelScale* scales) { readings_.useChannels(scales); }

    unsigned wantedDids(uint64_t now) const { return readings_.wanted(now); }

    void didRefused(unsigned i) {
        readings_.refuse(i);
        char line[32];
        snprintf(line, sizeof line, "channel %u refused", i);
        note(line);
    }

    void didReply(unsigned i, unsigned raw, uint64_t ms) {
        if (i >= oil::channels) return;
        const bool good = readings_.reply(i, raw, ms);
        raw_[i] = raw;
        if (!(seen_ & (1u << i))) {
            char line[48];
            snprintf(line, sizeof line, "channel %u raw=%u%s", i, raw, good ? "" : " rejected");
            note(line);
        }
        seen_ |= 1u << i;
    }

    void expire(uint64_t now) {
        readings_.tick(now);
        record(now);
    }

    void select(const SportData& data, unsigned* ids) {
        readings_.car(reported(data, SPORT_RPM, data.rpm), reported(data, SPORT_OIL, data.oil));
        render(readings_.view(), ids);
    }
    void blank(unsigned* ids) { render(oil::View(), ids); }

    oil::View view() const { return readings_.view(); }

private:
    static oil::Value reported(const SportData& data, unsigned bit, int number) {
        const oil::Value v = {data.valid & bit ? number : 0, (data.valid & bit) != 0};
        return v;
    }

    // hundredths of a bar as they are shown, to compare with a tester afterwards; -1 for a missing one
    void record(uint64_t ms) {
        if (recent(ms, logged_ms_, log_ms)) return;
        logged_ms_ = ms;
        const oil::View v = readings_.view();
        char line[128];
        snprintf(line, sizeof line, "state=%d now=%d lowest=%d highest=%d rpm=%d celsius=%d", v.state,
                 v.now.valid ? v.now.number : -1, v.lowest.valid ? v.lowest.number : -1,
                 v.highest.valid ? v.highest.number : -1, v.rpm.valid ? v.rpm.number : -1,
                 v.celsius.valid ? v.celsius.number : -99);
        note(line);
        // what the engine asks for beside what it has, to learn whether both count from zero
        snprintf(line, sizeof line, "raw 586F=%u 5862=%u 4201=%u", raw_[oil::pressure], raw_[oil::target],
                 raw_[oil::ambient]);
        note(line);
    }

    void render(const oil::View& v, unsigned* ids) {
        Models set;
        set.select(v, units_);
        show(set, ids);
    }

    units::Choice units_;
    unsigned seen_;
    uint64_t logged_ms_;
    unsigned raw_[oil::channels];
    oil::Readings readings_;
};
}
#endif
