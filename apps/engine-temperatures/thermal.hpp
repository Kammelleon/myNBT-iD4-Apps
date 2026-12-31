// SPDX-License-Identifier: GPL-3.0-only
// temperature units, warning thresholds and engine state
#ifndef APPS_ENGINE_TEMPERATURES_THERMAL_HPP
#define APPS_ENGINE_TEMPERATURES_THERMAL_HPP
#include "platform/sport-page/convert.hpp"
#include "platform/sport-page/images.hpp"
#include "platform/sport-page/samples.hpp"

namespace sport_page {
// the build for a manual gearbox has no gearbox oil, and backdrops of its own
#ifdef MANUAL_GEARBOX
enum { manual_gearbox = 1, backdrops = 55500 };
#else
enum { manual_gearbox = 0, backdrops = 55000 };
#endif

struct ThermalState {
    enum { coolant_hot = 118, oil_hot = 151, gearbox_hot = 121, air_hot = 65 };
    // the oil in a diesel's sump stays cooler than the filtered value that the gauge of a petrol engine follows
    enum { warm = 79, diesel_oil_warm = 65 };
    enum State { missing, warming, ready, hot };
    int oil_warm;

    ThermalState() : oil_warm(warm) {}

    // of the coolant, the oil and the gearbox
    int warmFrom(unsigned row) const { return row == 1 ? oil_warm : int(warm); }

    static State status(int degrees, bool valid, int red, int from = warm) {
        return !valid ? missing : degrees >= red ? hot : degrees >= from ? ready : warming;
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

    // what the engine asks of its electric fan, in percent; model+3 is the label, both blank in a car without it
    void fanReading(unsigned model, unsigned glyphs, unsigned label, const Sample& percent, bool present) {
        this->number(model, glyphs, 3, percent.value, percent.stamp != 0);
        if (!present) at(model) = glyphs + 11;
        at(model+3) = label + !present;
    }

    // whole degrees in the shown unit; the thresholds and bars stay in Celsius
    int shown(int celsius) const { return fahrenheit ? units::fahrenheit(celsius) : celsius; }

    State engineState(State water, State oil) {
        at(200) = backdrops + fahrenheit;
        at(201) = backdrops + 2 + fahrenheit;
        return combined(water, oil);
    }
};
}
#endif
