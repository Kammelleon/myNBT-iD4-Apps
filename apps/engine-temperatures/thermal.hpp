// SPDX-License-Identifier: GPL-3.0-only
// temperature units, warning thresholds and engine state
#ifndef APPS_ENGINE_TEMPERATURES_THERMAL_HPP
#define APPS_ENGINE_TEMPERATURES_THERMAL_HPP
#include "platform/sport-page/convert.hpp"
#include "platform/sport-page/images.hpp"
#include "platform/sport-page/samples.hpp"

namespace sport_page {
struct ThermalState {
    enum { coolant_hot = 118, oil_hot = 151, gearbox_hot = 121, air_hot = 65 };
    enum State { missing, warming, ready, hot };

    static State status(int degrees, bool valid, int red) {
        return !valid ? missing : degrees >= red ? hot : degrees >= 79 ? ready : warming;
    }

    static State combined(State water, State oil) {
        return water == hot || oil == hot ? hot : water < oil ? water : oil;
    }
};

template<unsigned last> struct Thermal : ImageSet<200, last>, ThermalState {
    using ImageSet<200, last>::at;
    bool fahrenheit;

    explicit Thermal(bool f) : fahrenheit(f) {}

    void reset() {}
    void revisit() {}
    void gearboxRate(const Sample&) {}

    // whole degrees in the shown unit; the thresholds and bars stay in Celsius
    int shown(int celsius) const { return fahrenheit ? units::fahrenheit(celsius) : celsius; }

    State engineState(State water, State oil) {
        at(200) = 55000 + fahrenheit;
        at(201) = 55002 + fahrenheit;
        return combined(water, oil);
    }
};
}
#endif
