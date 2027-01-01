// SPDX-License-Identifier: GPL-3.0-only
// the oil pressure, the engine against its targets and iDrive's performance values of one visit; the page only reads
#ifndef APPS_MODO_SOVIETICO_PAGE_SCREEN_HPP
#define APPS_MODO_SOVIETICO_PAGE_SCREEN_HPP
#include "apps/modo-sovietico/home.h"
#include "apps/modo-sovietico/readings.hpp"
#include "apps/modo-sovietico/style.hpp"
#include "platform/sport-channels/sport-channels.hpp"
#include "platform/sport-page/oil_sensor.hpp"
#include "platform/sport-page/sport-page.hpp"
#include "platform/sport-page/styled_screen.hpp"

namespace sport_page {
class Telemetry : public StyledScreen<Models> {
public:
    // the order of reader/files.cpp and installer/channels.js: those of health.h, then both of the oil
    enum { oil_channel = HEALTH_OIL, pressure_channel, channels };

    Telemetry() : units_(units::metric_units()) { useChannels(0); }

    unsigned readings() const { return SPORT_RPM | SPORT_KMH | SPORT_NM | SPORT_COOLANT | SPORT_OIL; }
    void units(const units::Choice& choice) { units_ = choice; }
    const HealthState& state() const { return state_; }
    oil::View pressure() const { return pressure_.view(); }

    void enter() {
        sport::ChannelScale scales[channels];
        useChannels(sport::readChannels(MODO_SOVIETICO_CHANNELS, scales, channels) ? scales : 0);
    }

    // the install's channels file, without which nothing is asked; for tests and enter()
    void useChannels(const sport::ChannelScale* scales) {
        loaded_ = scales != 0;
        state_ = HealthState();
        now_ms_ = 0;
        for (unsigned i = 0; i < channels; ++i) {
            scales_[i] = scales ? scales[i] : sport::ChannelScale();
            ranges_[i] = Range();
            if (loaded_ && !scales_[i].present) health_refuse(&state_, i);
        }
        oil_.enter(scales_[oil_channel], loaded_);
        pressure_.enter(scales_[pressure_channel], scales_[HEALTH_AMBIENT]);
    }

    unsigned wantedDids(uint64_t ms) const {
        if (!loaded_) return 0;
        return health_due(&state_, ms) | unsigned(oil_.wanted(ms)) << oil_channel |
               unsigned(pressure_.wanted()) << pressure_channel;
    }

    void didReply(unsigned i, unsigned raw, uint64_t ms) {
        if (!ms || i >= channels) return;
        if (i == oil_channel) return oil_.reply(raw, ms);
        oil_.othersAnswer(ms);
        if (i == HEALTH_AMBIENT) pressure_.air(raw, ms);
        record(i, raw, ms, i == pressure_channel ? pressure_.reply(raw, ms) : accept(i, raw, ms));
    }

    void didRefused(unsigned i) {
        if (i >= channels) return;
        if (i == oil_channel) return oil_.refuse();
        if (i == pressure_channel) pressure_.refuse();
        else health_refuse(&state_, i);
        char line[48];
        snprintf(line, sizeof line, "DID %04X refused", scales_[i].did);
        note(line);
    }

    void expire(uint64_t ms) {
        now_ms_ = ms;
        health_sample(&state_, 0, ms);
        oil_.expire(ms);
        pressure_.tick(ms);
    }

    void select(const SportData& data, unsigned* ids) {
        const SportData engine = oil_.measured(data);
        health_sample(&state_, &engine, now_ms_);
        const bool turning = (data.valid & SPORT_RPM) != 0;
        const oil::Value rpm = {turning ? data.rpm : 0, turning};
        pressure_.engine(rpm);
        const Readings all = {state_, engine, pressure_.view()};
        render(all, ids);
    }

    void blank(unsigned* ids) { render(Readings(), ids); }

private:
    struct Range {
        uint64_t logged_ms;
        unsigned low, high;
        Range() : logged_ms(0), low(0), high(0) {}
    };

    // what one unit of health.h is worth in the unit of the channel: hPa, MPa, lambda and degrees Celsius
    static double unit(unsigned i) {
        static const double units[HEALTH_OIL] = {0.0390625, 0.0390625, 0.0005, 0.0005, 1.0 / 4096, 1.0 / 4096,
                                                 0.25, 0.0390625};
        return units[i];
    }

    bool accept(unsigned i, unsigned raw, uint64_t ms) {
        const sport::ChannelScale& c = scales_[i];
        const double value = sport::scaled(c, raw);
        // charge air rounds once to whole degrees, kept in the quarter degrees the state stores
        const double units = i == HEALTH_CHARGE ? 4 * double(int32_t(value < 0 ? value - 0.5 : value + 0.5)) :
                                                  value / unit(i);
        // a raw zero with a Kelvin offset is no intake temperature
        const bool wild = i == HEALTH_CHARGE && (value < -50 || value > 250);
        if (!c.present || (c.bytes < 4 && raw >> (8 * c.bytes)) || units > 2e9 || units < -2e9 || wild) {
            state_.values[i].valid = 0;
            return false;
        }
        return health_value(&state_, i, int32_t(units < 0 ? units - 0.5 : units + 0.5), ms);
    }

    // the raw value as the engine gave it and how far it went, to compare with a tester afterwards
    void record(unsigned i, unsigned raw, uint64_t ms, bool good) {
        if (!good) return;
        Range& range = ranges_[i];
        if (!range.logged_ms || raw < range.low) range.low = raw;
        if (!range.logged_ms || raw > range.high) range.high = raw;
        if (recent(ms, range.logged_ms, 10000)) return;
        range.logged_ms = ms;
        char line[120];
        snprintf(line, sizeof line, "DID %04X ms=%llu raw=%u raw_min=%u raw_max=%u", scales_[i].did,
                 (unsigned long long)ms, raw, range.low, range.high);
        note(line);
    }

    void render(const Readings& all, unsigned* ids) {
        Models target;
        target.select(all, units_);
        show(target, ids);
    }

    HealthState state_;
    sport::ChannelScale scales_[channels];
    Range ranges_[channels];
    OilSensor oil_;
    oil::Pressure pressure_;
    uint64_t now_ms_;
    bool loaded_;
    units::Choice units_;
};
}
#endif
