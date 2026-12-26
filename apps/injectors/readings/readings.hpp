// SPDX-License-Identifier: GPL-3.0-only
// the replies of the engine control unit, their ranges and ages, and what the page shows of them
#ifndef APPS_INJECTORS_READINGS_READINGS_HPP
#define APPS_INJECTORS_READINGS_READINGS_HPP
#include "platform/sport-channels/sport-channels.hpp"
#include <stdint.h>

namespace injectors {

// the order of reader/files.cpp and installer/channels.js; neighbours are read together
enum { cylinders = 6 };  // the most the page draws
enum Channel { correction, battery = cylinders, fitted, charge, channels };

// Hundredths of mg per stroke, read off the dashed lines of ISTA's display. The mark is a rule of thumb, only drawn.
enum { most = 400, least = -500, mark = 200 };

struct Value {
    int number;
    bool valid;
};

// what iDrive itself reports
struct Car {
    Value rpm, kmh, coolant;
};

struct View {
    enum State { empty, unset, waiting, standing, revving, cold, noticeable, states };
    State state;
    unsigned fitted;              // cylinders the engine has
    Value correction[cylinders];  // hundredths of mg per stroke
    bool beyond[cylinders];       // over a limit while the car stands with its engine idling
    Value battery;                // hundredths of a volt
    Value charge, rpm, coolant;
};

class Readings {
public:
    enum { fresh_ms = 10000, charge_ms = 300000, charge_every_ms = 60000 };
    enum { off_rpm = 100, idle_from = 600, idle_to = 1000, warm_c = 70 };

    Readings() : fitted_(0) { reset(); }

    // the number of cylinders outlives a visit
    void reset() {
        for (unsigned i = 0; i < channels; ++i) {
            stamp_[i] = 0;
            value_[i] = 0;
            refused_[i] = false;
        }
        now_ms_ = 0;
    }

    void refuse(unsigned i) { refused_[i] = true; }
    void expire(uint64_t now) { now_ms_ = now; }

    unsigned wanted(uint64_t now) const {
        unsigned mask = 0;
        for (unsigned i = 0; i < channels; ++i) {
            if (!refused_[i] && due(i, now)) mask |= 1u << i;
        }
        return mask;
    }

    // false for a reply that no engine can mean
    bool reply(unsigned i, const sport::ChannelScale& scale, unsigned raw, uint64_t ms) {
        const double value = sport::scaled(scale, raw);
        const bool good = ms && allowed(i, value);
        if (ms > now_ms_) now_ms_ = ms;
        stamp_[i] = good ? ms : 0;
        value_[i] = good ? value : 0;
        if (i == fitted && good) fitted_ = unsigned(value);
        return good;
    }

    View view(const Car& car) const {
        View v = View();
        const bool off = car.rpm.valid && car.rpm.number < off_rpm;
        const bool idling = car.rpm.valid && car.rpm.number >= idle_from && car.rpm.number <= idle_to;
        const bool stands = car.kmh.valid && !car.kmh.number;
        bool any = false, beyond = false;
        for (unsigned i = 0; i < channels; ++i) any = any || (i != fitted && known(i));
        v.fitted = drawn();
        for (unsigned i = 0; i < v.fitted; ++i) {
            // the control unit keeps its last corrections when the engine stops
            if (off) continue;
            v.correction[i] = shown(correction + i, 100);
            const int number = v.correction[i].number;
            v.beyond[i] = idling && stands && (number > most || number < least);
            beyond = beyond || v.beyond[i];
        }
        v.battery = shown(battery, 100);
        v.charge = shown(charge, 1);
        v.rpm = car.rpm;
        v.coolant = car.coolant;
        v.state = !any ? View::waiting : off ? View::standing :
                  (car.rpm.valid && !idling) || (car.kmh.valid && !stands) ? View::revving :
                  car.coolant.valid && car.coolant.number < warm_c ? View::cold :
                  beyond ? View::noticeable : View::empty;
        return v;
    }

private:
    unsigned drawn() const { return fitted_ ? fitted_ : unsigned(cylinders); }

    bool due(unsigned i, uint64_t now) const {
        if (i == charge) return !stamp_[i] || now >= stamp_[i] + charge_every_ms;
        return i == fitted ? !fitted_ : i >= cylinders || i < drawn();
    }

    bool known(unsigned i) const {
        const uint64_t limit = i == charge ? charge_ms : fresh_ms;
        return stamp_[i] && now_ms_ >= stamp_[i] && now_ms_ - stamp_[i] <= limit;
    }

    // the ends of the correction's and the battery's range stand for a missing signal
    static bool allowed(unsigned i, double value) {
        switch (i) {
            case battery: return value > 6 && value < 20;
            case fitted: return value >= 3 && value <= cylinders;
            case charge: return value >= 0 && value <= 100;
            default: return value > -50 && value < 50;
        }
    }

    Value shown(unsigned i, int factor) const {
        const double value = value_[i] * factor;
        const Value v = {known(i) ? int(value < 0 ? value - 0.5 : value + 0.5) : 0, known(i)};
        return v;
    }

    uint64_t stamp_[channels], now_ms_;
    double value_[channels];
    bool refused_[channels];
    unsigned fitted_;  // 0 until the control unit has said it
};

}
#endif
