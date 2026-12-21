// SPDX-License-Identifier: GPL-3.0-only
// temperature digits, bar levels and warm-up indicators
#ifndef APPS_ENGINE_TEMPERATURES_MODELS_HPP
#define APPS_ENGINE_TEMPERATURES_MODELS_HPP
#include "apps/engine-temperatures/thermal.hpp"

namespace sport_page {
struct ThermalPanel : Thermal<235> {
    explicit ThermalPanel(bool f) : Thermal<235>(f) {}

    State row(unsigned index, int degrees, bool valid, int red) {
        const unsigned model = 201 + index * 5;
        const State state = status(degrees, valid, red);
        number(model, 55001, 3, shown(degrees), valid);
        at(model+3) = 55037 + state;
        const unsigned lit = valid ? level(degrees-40, 120, 40) : 0;
        at(model+4) = 55045 + 41 * index + lit;
        at(232+index) = 55229 + 41 * index + lit;
        return state;
    }

    // warm-up ends when both readings are past warming, even while one of them is too hot
    State engine(const SportData& data, State* warm_up = 0) {
        at(200) = fahrenheit ? 55352 : 55000;
        at(235) = fahrenheit ? 55353 : 55228;
        const State water = row(0, data.coolant, data.valid & SPORT_COOLANT, coolant_hot);
        const State oilState = row(1, data.oil, data.valid & SPORT_OIL, oil_hot);
        const State state = water == hot || oilState == hot ? hot : water < oilState ? water : oilState;
        if (warm_up) *warm_up = water < oilState ? water : oilState;
        at(220) = 55041 + state;
        return state;
    }

    void diagnostics(const Sample& air, const Sample& gearbox) {
        row(2, gearbox.value, gearbox.stamp != 0, gearbox_hot);
        number(216, air.stamp && air.value >= air_hot ? 55025 : 55013, 3, shown(air.value), air.stamp != 0);
        at(219) = 55168 + (air.stamp ? level(air.value, 90, 30) : 0);
    }
};
}
#endif
