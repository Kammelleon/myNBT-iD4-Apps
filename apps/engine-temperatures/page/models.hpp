// SPDX-License-Identifier: GPL-3.0-only
// temperature digits, blade levels and warm-up indicators
#ifndef APPS_ENGINE_TEMPERATURES_MODELS_HPP
#define APPS_ENGINE_TEMPERATURES_MODELS_HPP
#include "platform/sport-page/convert.hpp"
#include "platform/sport-page/images.hpp"
#include "platform/sport-page/dial.hpp"

namespace sport_page {
struct ThermalPanel : ImageSet<200, 256> {
    enum State { missing, warming, ready, hot };
    bool fahrenheit;

    explicit ThermalPanel(bool f) : fahrenheit(f) {}

    // whole degrees in the shown unit; the thresholds and bars stay in Celsius
    int shown(int celsius) const { return fahrenheit ? units::fahrenheit(celsius) : celsius; }

    State row(unsigned index, int degrees, bool valid, int red) {
        const State state = !valid ? missing : degrees >= red ? hot : degrees >= 79 ? ready : warming;
        centered(220 + index * 5, state == hot ? 55096 : state == warming ? 55108 : 55084, 3, shown(degrees), valid);
        const unsigned lit = valid ? level(degrees-40, 120, 6 * dial::blades) : 0;
        for (unsigned i = 0; i < 6; ++i) at(202 + index * 6 + i) = dial::image(55004, i, lit);
        return state;
    }

    void clockDigits(int seconds) {
        number(246, 55172, 5, 0, false);
        if (seconds < 0 || seconds >= 6000) return;
        at(246) = 55172 + seconds % 10;
        at(247) = 55172 + seconds / 10 % 6;
        at(248) = 55184;
        at(249) = 55172 + seconds / 60 % 10;
        if (seconds >= 600) at(250) = 55172 + seconds / 600;
    }

    void trend(int celsius_tenths) {
        const int tenths = fahrenheit && celsius_tenths != 1000 ? units::fahrenheit_change(celsius_tenths)
                                                                : celsius_tenths;
        const bool show = tenths >= -999 && tenths <= 999;
        const unsigned magnitude = tenths < 0 ? -tenths : tenths;
        for (unsigned i = 251; i <= 255; ++i) at(i) = 55196;
        at(256) = !show ? 55201 : fahrenheit ? 55200 : 55199;
        if (!show) return;
        if (magnitude >= 100) at(252) = 55185 + magnitude / 100;
        at(magnitude >= 100 ? 251 : 252) = tenths < 0 ? 55195 : 55197;
        at(253) = 55185 + magnitude / 10 % 10;
        at(254) = 55198;
        at(255) = 55185 + magnitude % 10;
    }

    // warm-up ends when both readings are past warming, even while one of them is too hot
    State engine(const SportData& data, State* warm_up = 0) {
        at(200) = 55000 + fahrenheit;
        at(201) = 55002 + fahrenheit;
        const State water = row(0, data.coolant, data.valid & SPORT_COOLANT, 118);
        const State oilState = row(1, data.oil, data.valid & SPORT_OIL, 151);
        const State state = water == hot || oilState == hot ? hot : water < oilState ? water : oilState;
        if (warm_up) *warm_up = water < oilState ? water : oilState;
        at(245) = 55168 + state;
        return state;
    }

    void diagnostics(const Sample& air, const Sample& gearbox) {
        row(2, gearbox.value, gearbox.stamp != 0, 121);
        const bool red = air.stamp && air.value >= 65;
        number(239, red ? 55132 : 55120, 3, shown(air.value), air.stamp != 0);
        number(242, red ? 55156 : 55144, 3, shown(air.value), air.stamp != 0);
        const unsigned lit = air.stamp ? level(air.value, 90, 4 * dial::blades) : 0;
        for (unsigned i = 0; i < 4; ++i) at(235+i) = dial::image(55052, i, lit);
    }
};
}
#endif
