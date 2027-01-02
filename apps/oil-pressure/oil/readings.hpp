// SPDX-License-Identifier: GPL-3.0-only
// the replies of the engine control unit: the absolute oil pressure, the air pressure and the oil sensor
#ifndef APPS_OIL_PRESSURE_OIL_READINGS_HPP
#define APPS_OIL_PRESSURE_OIL_READINGS_HPP
#include "apps/oil-pressure/oil/extremes.hpp"
#include "apps/oil-pressure/oil/view.hpp"
#include "platform/sport-channels/sport-channels.hpp"

namespace oil {
// the order of reader/files.cpp and installer/channels.js
enum Channel { pressure, ambient, sensor, aim, channels };

class Readings {
public:
    enum { fresh_ms = 2500, ambient_ms = 120000, sensor_ms = 15000 };
    enum { ambient_every_ms = 30000, sensor_every_ms = 5000, sensor_patience_ms = 6000, running_rpm = 500 };
    enum { aim_every_ms = 1000 };

    Readings() { useChannels(0); }

    void useChannels(const sport::ChannelScale* scales) {
        for (unsigned i = 0; i < channels; ++i) scale_[i] = scales ? scales[i] : sport::ChannelScale();
        reset();
    }

    void reset() {
        for (unsigned i = 0; i < channels; ++i) {
            stamp_[i] = answered_[i] = 0;
            value_[i] = 0;
            refused_[i] = !scale_[i].present;
        }
        extremes_ = Extremes();
        rpm_ = idrive_oil_ = Value();
        now_ms_ = silent_from_[sensor] = silent_from_[aim] = 0;
        untold_ = false;
    }

    bool loaded() const { return scale_[pressure].present && scale_[ambient].present; }

    unsigned wanted(uint64_t now) const {
        if (!loaded()) return 0;
        unsigned mask = refused_[pressure] ? 0 : 1u << pressure;
        if (!refused_[ambient] && due(ambient, now)) mask |= 1u << ambient;
        if (!refused_[sensor] && answered_[pressure] && due(sensor, now)) mask |= 1u << sensor;
        if (!refused_[aim] && answered_[pressure] && due(aim, now)) mask |= 1u << aim;
        return mask;
    }

    void refuse(unsigned i) {
        if (i >= channels) return;
        refused_[i] = true;
        stamp_[i] = 0;
    }

    // false for a reply that no engine can mean
    bool reply(unsigned i, unsigned raw, uint64_t ms) {
        const double value = sport::scaled(scale_[i], raw);
        if (ms > now_ms_) now_ms_ = ms;
        const bool good = allowed(i, value);
        answered_[i] = ms;
        // the air around is still the same after one bad answer, which is asked again at once
        if (good || i != ambient) {
            stamp_[i] = good ? ms : 0;
            value_[i] = good ? value : 0;
        }
        untold_ = untold_ || (good && i == pressure);
        return good;
    }

    void tick(uint64_t now) {
        now_ms_ = now;
        patience(sensor, now);
        patience(aim, now);
    }

    // engine speed and the oil temperature that iDrive reports, at the time of the last tick
    void car(const Value& rpm, const Value& oil) {
        rpm_ = rpm;
        idrive_oil_ = oil;
        extremes_.engine(running(), now_ms_);
        const Value v = relative(pressure);
        // the first pressure waits for the air pressure
        if (untold_ && v.valid) extremes_.sample(v, stamp_[pressure]);
        untold_ = untold_ && !v.valid && running();
    }

    View view() const {
        View v = View();
        v.now = relative(pressure);
        v.aim = relative(aim);
        v.lowest = extremes_.lowest();
        v.highest = extremes_.highest();
        v.rpm = rpm_;
        v.celsius = idrive_oil_;
        if (fresh(sensor, sensor_ms)) {
            const Value own = {int(value_[sensor] < 0 ? value_[sensor] - 0.5 : value_[sensor] + 0.5), true};
            v.celsius = own;
        }
        v.state = !loaded() ? View::unset : rpm_.valid && !running() ? View::off :
                  v.now.valid ? View::running : View::waiting;
        return v;
    }

private:
    // A silent value costs the pressure five seconds each time, so it is given up while the pressure answers
    // and the engine runs: with the ignition off nothing answers.
    void patience(unsigned i, uint64_t now) {
        const bool asked = loaded() && !refused_[i] && due(i, now);
        if (!asked || !answered_[pressure] || !running()) silent_from_[i] = 0;
        else if (!silent_from_[i]) silent_from_[i] = now;
        else if (now >= silent_from_[i] + sensor_patience_ms) refuse(i);
    }
    bool running() const { return rpm_.valid && rpm_.number >= running_rpm; }
    bool due(unsigned i, uint64_t now) const {
        if (i == ambient) return !stamp_[i] || now >= stamp_[i] + ambient_every_ms;
        return !answered_[i] || now >= answered_[i] + (i == aim ? unsigned(aim_every_ms) : unsigned(sensor_every_ms));
    }
    bool fresh(unsigned i, uint64_t limit) const { return stamp_[i] && now_ms_ <= stamp_[i] + limit; }

    // zero degrees is a sensor that is not there
    static bool allowed(unsigned i, double value) {
        if (i == sensor) return value > -50 && value < 200 && (value > 0.004 || value < -0.004);
        return i == ambient ? value > 500 && value < 1200 : value > 500 && value < 15000;
    }

    // a sensor reads the air around while the engine stands, give or take a little
    Value relative(unsigned i) const {
        Value v = {0, fresh(i, fresh_ms) && fresh(ambient, ambient_ms)};
        if (v.valid) v.number = int((value_[i] - value_[ambient]) / 10 + 0.5);
        if (v.number < 0) v.number = 0;
        return v;
    }

    sport::ChannelScale scale_[channels];
    uint64_t stamp_[channels], answered_[channels], now_ms_, silent_from_[channels];
    double value_[channels];
    bool refused_[channels], untold_;
    Extremes extremes_;
    Value rpm_, idrive_oil_;
};
}
#endif
