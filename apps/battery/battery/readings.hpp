// SPDX-License-Identifier: GPL-3.0-only
// the raw replies of the engine control unit and iDrive's charge: their scales, ranges and ages
#ifndef APPS_BATTERY_BATTERY_READINGS_HPP
#define APPS_BATTERY_BATTERY_READINGS_HPP
#include "apps/battery/battery/view.hpp"
#include "platform/sport-channels/sport-channels.hpp"

namespace battery {

// the order of reader/files.cpp and installer/channels.js
enum Channel { voltage, current, temperature, alternator, wanted, rest_80ma, rest_200ma, rest_1000ma, channels };

class Readings {
public:
    enum { fresh_ms = 10000, slow_ms = 300000, rest_ms = 60000, percent_ms = 10000 };

    Readings() : percent_(0), known_(false) { reset(); }

    void reset() {
        for (unsigned i = 0; i < channels; ++i) {
            stamp_[i] = 0;
            value_[i] = 0;
            refused_[i] = false;
        }
        percent_stamp_ = now_ms_ = 0;  // the last charge outlives the visit
    }

    // what it said before is gone as well
    void refuse(unsigned i) {
        refused_[i] = true;
        stamp_[i] = 0;
    }

    // what the unit counted while the car stood does not change on the way
    unsigned asks(uint64_t now) const {
        unsigned mask = 0;
        for (unsigned i = 0; i < channels; ++i)
            if (!refused_[i] && (i < rest_80ma || !stamp_[i] || now >= stamp_[i] + rest_ms)) mask |= 1u << i;
        return mask;
    }

    // false for a reply that no battery can mean; every byte FF stands for a sensor without a value
    bool reply(unsigned i, const sport::ChannelScale& scale, unsigned raw, uint64_t ms) {
        const double value = sport::scaled(scale, raw);
        const bool none = i < rest_80ma && raw == (scale.bytes == 1 ? 0xFFu : 0xFFFFu);
        const bool good = ms && !none && allowed(i, value);
        if (ms > now_ms_) now_ms_ = ms;
        stamp_[i] = good ? ms : 0;
        value_[i] = good ? value : 0;
        return good;
    }

    void charge(int percent, bool valid, uint64_t ms) {
        percent_stamp_ = valid ? ms : 0;
        if (!valid) return;
        percent_ = percent;
        known_ = true;
    }

    void expire(uint64_t now) { now_ms_ = now; }

    View view() const {
        View v = View();
        const Value last = {known_ ? percent_ : 0, known_};
        v.percent = last;
        v.old = known_ && !shown(percent_, percent_stamp_, percent_ms).valid;
        v.volts = value(voltage, 10);
        v.amps = value(current, value_[current] < 0 ? -10 : 10);
        v.celsius = value(temperature, 10);
        v.alternator = value(alternator, 1);
        if (v.alternator.number < 0) v.alternator.number = 0;
        v.wanted = value(wanted, 10);
        // 10.6 V is what the unit holds while it wants nothing of the alternator
        if (v.wanted.number <= 106) v.wanted.valid = false;
        v.drain = drain();
        v.state = state(v);
        return v;
    }

private:
    static bool allowed(unsigned i, double value) {
        switch (i) {
            case voltage: return value > 6 && value < 18;
            case current: return value >= -200 && value < 2000;
            case temperature: return value > -50 && value < 100;
            case alternator: return value > -20 && value < 400;
            case wanted: return value >= 10 && value < 17;
            default: return value >= 0;
        }
    }

    Value shown(double number, uint64_t stamp, uint64_t limit_ms) const {
        const bool known = stamp && now_ms_ >= stamp && now_ms_ - stamp <= limit_ms;
        const Value v = {!known ? 0 : int(number < 0 ? number - 0.5 : number + 0.5), known};
        return v;
    }
    Value value(unsigned i, double factor) const {
        return shown(value_[i] * factor, stamp_[i], i < rest_80ma ? fresh_ms : slow_ms);
    }

    // the three classes of the unit's own history count apart
    Value drain() const {
        Value sum = {0, true};
        double minutes = 0;
        for (unsigned i = rest_80ma; i < channels; ++i) {
            minutes += value_[i];
            sum.valid = sum.valid && value(i, 1).valid;
        }
        if (sum.valid) sum.number = int(minutes + 0.5);
        return sum;
    }

    // Current into the battery is negative: seen in cars with 14 V and more, positive with less than 13.
    View::State state(const View& v) const {
        if (!v.amps.valid) return View::waiting;
        return value_[current] <= -1 ? View::charging : value_[current] >= 1 ? View::supplying : View::steady;
    }

    uint64_t stamp_[channels], percent_stamp_, now_ms_;
    double value_[channels];
    int percent_;
    bool known_;
    bool refused_[channels];
};

}
#endif
