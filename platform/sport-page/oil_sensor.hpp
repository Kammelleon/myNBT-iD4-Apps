// SPDX-License-Identifier: GPL-3.0-only
// the oil temperature from the engine's own sensor in place of iDrive's value, which follows the cluster's gauge
#ifndef PLATFORM_SPORT_PAGE_OIL_SENSOR_HPP
#define PLATFORM_SPORT_PAGE_OIL_SENSOR_HPP
#include "platform/sport-channels/sport-channels.hpp"
#include "platform/sport-page/samples.hpp"
#include "platform/sport-page/session.hpp"
#include <stdio.h>

namespace sport_page {
class OilSensor {
    // a rejected answer is asked for again before the reader's ten-second idle exit, which would cost a start
    enum { first_ms = 4000, held_ms = 15000, repeat_ms = 2001, rejected_ms = 8000, fresh_ms = 6001 };
    enum { silent_ms = 10000 };
    enum { log_ms = 10000, log_c = 5, lowest_c = -40, highest_c = 200 };

public:
    OilSensor() { enter(sport::ChannelScale(), false); }

    // a new visit; iDrive's value stays without a channels file or when the file lacks the sensor
    void enter(const sport::ChannelScale& scale, bool loaded) {
        scale_ = scale;
        absent_ = !loaded || !scale.present;
        rejected_ = seen_rejection_ = false;
        sample_ = Sample();
        now_ms_ = until_ms_ = replied_ms_ = others_ms_ = logged_ms_ = 0;
        logged_c_ = 0;
    }

    bool wanted(uint64_t now) const {
        return !absent_ && !recent(now, replied_ms_, rejected_ ? rejected_ms : repeat_ms);
    }

    void reply(unsigned raw, uint64_t stamp) {
        if (absent_ || !stamp) return;
        const double value = sport::scaled(scale_, raw);
        const bool fits = scale_.bytes == 4 || !(raw >> (8 * scale_.bytes));
        // a sensor that is not there answers exactly zero degrees for ever
        const bool nothing = value < 0.004 && value > -0.004;
        const int degrees = value > 1e6 || value < -1e6 ? 100000 : int(value < 0 ? value - 0.5 : value + 0.5);
        const bool valid = fits && !nothing && degrees >= lowest_c && degrees <= highest_c;
        record(raw, degrees, stamp, valid);
        sample_ = Sample();
        if (!valid) return;
        sample_.stamp = stamp;
        sample_.value = degrees;
        until_ms_ = stamp + held_ms;
    }

    void refuse() { drop("refused"); }

    // Another value of the same reader has answered. Each timeout of a silent sensor ends the reader for all of them,
    // so a sensor that says nothing for ten seconds after the first of those is not asked again this visit.
    void othersAnswer(uint64_t stamp) {
        if (absent_ || replied_ms_) return;
        if (!others_ms_) others_ms_ = stamp;
        if (!recent(stamp, others_ms_, silent_ms)) drop("silent");
    }

    void expire(uint64_t now) {
        now_ms_ = now;
        if (!until_ms_) until_ms_ = now + first_ms;
        if (!recent(now, sample_.stamp, fresh_ms)) sample_ = Sample();
    }

    // whether the sensor's sample is the one to show; it is empty while an answer is due
    bool decides() const { return !absent_ && now_ms_ < until_ms_; }
    const Sample& sample() const { return sample_; }

    SportData measured(SportData data) const {
        if (!decides()) return data;
        data.valid = sample_.stamp ? data.valid | SPORT_OIL : data.valid & ~SPORT_OIL;
        data.oil = sample_.value;
        return data;
    }

private:
    void drop(const char* reason) {
        absent_ = true;
        sample_ = Sample();
        char text[32];
        snprintf(text, sizeof text, "%04X %s", scale_.did, reason);
        note(text);
    }

    void record(unsigned raw, int degrees, uint64_t stamp, bool valid) {
        const bool first = !replied_ms_ || (!valid && !seen_rejection_);
        replied_ms_ = stamp;
        rejected_ = !valid;
        seen_rejection_ |= rejected_;
        const int change = degrees - logged_c_;
        if (!first && (recent(stamp, logged_ms_, log_ms) || (change > -log_c && change < log_c))) return;
        logged_ms_ = stamp;
        logged_c_ = degrees;
        char text[128];
        snprintf(text, sizeof text, "%04X ms=%llu raw=%u C=%d %s", scale_.did, (unsigned long long)stamp, raw,
                 degrees, valid ? "accepted" : "rejected");
        note(text);
    }

    sport::ChannelScale scale_;
    bool absent_, rejected_, seen_rejection_;
    Sample sample_;
    uint64_t now_ms_, until_ms_, replied_ms_, others_ms_, logged_ms_;
    int logged_c_;
};
}
#endif
