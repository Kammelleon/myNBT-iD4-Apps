// SPDX-License-Identifier: GPL-3.0-only
// temperature units, warning thresholds and engine state
#ifndef APPS_ENGINE_TEMPERATURES_THERMAL_HPP
#define APPS_ENGINE_TEMPERATURES_THERMAL_HPP
#include "platform/sport-page/convert.hpp"
#include "platform/sport-page/images.hpp"
#include "platform/sport-page/samples.hpp"

namespace sport_page {
template<unsigned last> struct Thermal : ImageSet<200, last> {
    enum { count = last - 199, coolant_hot = 118, oil_hot = 151, gearbox_hot = 121, air_hot = 65 };
    using ImageSet<200, last>::at;
    using ImageSet<200, last>::number;
    enum State { missing, warming, ready, hot };
    bool fahrenheit;

    explicit Thermal(bool f) : fahrenheit(f) {}

    void reset() {}
    void gearboxRate(const Sample&) {}

    // whole degrees in the shown unit; the thresholds and bars stay in Celsius
    int shown(int celsius) const { return fahrenheit ? units::fahrenheit(celsius) : celsius; }

    static State status(int degrees, bool valid, int red) {
        return !valid ? missing : degrees >= red ? hot : degrees >= 79 ? ready : warming;
    }

    State engineState(State water, State oil) {
        at(200) = 55000 + fahrenheit;
        at(201) = 55002 + fahrenheit;
        return water == hot || oil == hot ? hot : water < oil ? water : oil;
    }
};
}
#endif
