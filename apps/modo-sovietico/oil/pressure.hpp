// SPDX-License-Identifier: GPL-3.0-only
// the engine's replies with the absolute oil pressure and the air pressure, as one pressure above the air around
#ifndef APPS_MODO_SOVIETICO_OIL_PRESSURE_HPP
#define APPS_MODO_SOVIETICO_OIL_PRESSURE_HPP
#include "apps/modo-sovietico/oil/extremes.hpp"
#include "apps/modo-sovietico/oil/view.hpp"
#include "platform/sport-channels/sport-channels.hpp"

namespace oil {
class Pressure {
public:
    enum { fresh_ms = 2500, air_ms = 120000, running_rpm = 500 };

    Pressure() { enter(sport::ChannelScale(), sport::ChannelScale()); }

    // a new visit
    void enter(const sport::ChannelScale& oil, const sport::ChannelScale& air) {
        oil_ = Input(oil);
        air_ = Input(air);
        extremes_ = Extremes();
        rpm_ = Value();
        now_ms_ = 0;
        refused_ = untold_ = false;
    }

    // it changes too fast to leave out a round of the reader
    bool wanted() const { return oil_.scale.present && air_.scale.present && !refused_; }

    void refuse() {
        refused_ = true;
        oil_.stamp = 0;
    }

    // false for a reply that no engine can mean
    bool reply(unsigned raw, uint64_t ms) {
        const double hpa = sport::scaled(oil_.scale, raw);
        const bool good = hpa > 500 && hpa < 15000;
        oil_.stamp = good ? ms : 0;
        oil_.hpa = good ? hpa : 0;
        untold_ = untold_ || good;
        return good;
    }

    // the air around is still the same after one bad answer
    void air(unsigned raw, uint64_t ms) {
        const double hpa = sport::scaled(air_.scale, raw);
        if (hpa <= 500 || hpa >= 1200) return;
        air_.stamp = ms;
        air_.hpa = hpa;
    }

    void tick(uint64_t now) { now_ms_ = now; }

    // iDrive's engine speed at the time of the last tick
    void engine(const Value& rpm) {
        rpm_ = rpm;
        extremes_.engine(running(), now_ms_);
        const Value v = relative();
        // the first pressure waits for the air pressure
        if (untold_ && v.valid) extremes_.sample(v, oil_.stamp);
        untold_ = untold_ && !v.valid && running();
    }

    View view() const {
        const View v = {relative(), extremes_.lowest(), extremes_.highest()};
        return v;
    }

private:
    struct Input {
        sport::ChannelScale scale;
        uint64_t stamp;
        double hpa;
        explicit Input(const sport::ChannelScale& s = sport::ChannelScale()) : scale(s), stamp(0), hpa(0) {}
        bool fresh(uint64_t now, uint64_t limit) const { return stamp && now <= stamp + limit; }
    };

    bool running() const { return rpm_.valid && rpm_.number >= running_rpm; }

    // a sensor reads the air around while the engine stands, give or take a little
    Value relative() const {
        Value v = {0, oil_.fresh(now_ms_, fresh_ms) && air_.fresh(now_ms_, air_ms)};
        if (v.valid) v.number = int((oil_.hpa - air_.hpa) / 10 + 0.5);
        if (v.number < 0) v.number = 0;
        return v;
    }

    Input oil_, air_;
    Extremes extremes_;
    Value rpm_;
    uint64_t now_ms_;
    bool refused_, untold_;
};
}
#endif
