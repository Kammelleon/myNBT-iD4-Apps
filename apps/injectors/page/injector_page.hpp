// SPDX-License-Identifier: GPL-3.0-only
// the smooth running corrections of a diesel's injectors and its battery; it only reads
#ifndef APPS_INJECTORS_PAGE_INJECTOR_PAGE_HPP
#define APPS_INJECTORS_PAGE_INJECTOR_PAGE_HPP
#include "apps/injectors/home.h"
#include "apps/injectors/style.hpp"
#include "platform/sport-page/sport-page.hpp"
#include "platform/sport-page/styled_screen.hpp"

namespace sport_page {
class InjectorPage : public StyledScreen<Models> {
public:
    enum { log_ms = 10000 };

    InjectorPage() : loaded_(false), car_(), seen_(0), logged_ms_(0) {}

    unsigned readings() const { return SPORT_RPM | SPORT_KMH | SPORT_COOLANT; }

    void enter() {
        readings_.reset();
        seen_ = 0;
        logged_ms_ = 0;
        loaded_ = sport::readChannels(INJECTORS_CHANNELS, scales_, injectors::channels);
        absent();
    }

    // the install's channels file; for tests and enter()
    void useChannels(const sport::ChannelScale* scales) {
        for (unsigned i = 0; i < injectors::channels; ++i) scales_[i] = scales[i];
        loaded_ = true;
        absent();
    }

    unsigned wantedDids(uint64_t now) const { return loaded_ ? readings_.wanted(now) : 0; }

    void didRefused(unsigned i) {
        if (i >= injectors::channels) return;
        readings_.refuse(i);
        char line[32];
        snprintf(line, sizeof line, "DID %04X refused", scales_[i].did);
        note(line);
    }

    void didReply(unsigned i, unsigned raw, uint64_t ms) {
        if (!loaded_ || i >= injectors::channels) return;
        const bool good = readings_.reply(i, scales_[i], raw, ms);
        if (!(seen_ & (1u << i))) {
            char line[64];
            snprintf(line, sizeof line, "DID %04X raw=%u%s", scales_[i].did, raw, good ? "" : " rejected");
            note(line);
        }
        seen_ |= 1u << i;
        if (i == injectors::battery) record(ms);
    }

    void expire(uint64_t now) { readings_.expire(now); }
    void select(const SportData& data, unsigned* ids) {
        car_.rpm = reported(data, SPORT_RPM, data.rpm);
        car_.kmh = reported(data, SPORT_KMH, data.kmh);
        car_.coolant = reported(data, SPORT_COOLANT, data.coolant);
        render(view(), ids);
    }
    void blank(unsigned* ids) { render(injectors::View(), ids); }

    injectors::View view() const {
        injectors::View v = readings_.view(car_);
        if (!loaded_) v.state = injectors::View::unset;
        return v;
    }

private:
    static injectors::Value reported(const SportData& data, unsigned bit, int number) {
        const injectors::Value v = {data.valid & bit ? number : 0, (data.valid & bit) != 0};
        return v;
    }

    // a value that the engine's table lacks is never asked
    void absent() {
        bool any = false;
        for (unsigned i = 0; loaded_ && i < injectors::channels; ++i) {
            if (!scales_[i].present) readings_.refuse(i);
            any = any || (i < injectors::cylinders && scales_[i].present);
        }
        loaded_ = any;
    }

    // hundredths as they are shown, to compare with a tester afterwards; - for a missing one
    void record(uint64_t ms) {
        if (recent(ms, logged_ms_, log_ms)) return;
        logged_ms_ = ms;
        const injectors::View v = view();
        char line[160];
        int size = snprintf(line, sizeof line, "corr_c1to6=");
        for (unsigned i = 0; i < injectors::cylinders; ++i)
            size += put(line + size, sizeof line - size, v.correction[i]);
        size += snprintf(line + size, sizeof line - size, " batt=");
        size += put(line + size, sizeof line - size, v.battery);
        size += snprintf(line + size, sizeof line - size, " soc=");
        size += put(line + size, sizeof line - size, v.charge);
        size += snprintf(line + size, sizeof line - size, " rpm=");
        size += put(line + size, sizeof line - size, v.rpm);
        size += snprintf(line + size, sizeof line - size, " coolant=");
        size += put(line + size, sizeof line - size, v.coolant);
        snprintf(line + size, sizeof line - size, " cylinders=%u", v.fitted);
        note(line);
    }

    static int put(char* text, unsigned size, const injectors::Value& v) {
        return v.valid ? snprintf(text, size, "%d;", v.number) : snprintf(text, size, "-;");
    }

    void render(const injectors::View& v, unsigned* ids) {
        Models set;
        set.select(v);
        show(set, ids);
    }

    bool loaded_;
    injectors::Car car_;
    unsigned seen_;
    uint64_t logged_ms_;
    sport::ChannelScale scales_[injectors::channels];
    injectors::Readings readings_;
};
}
#endif
