// SPDX-License-Identifier: GPL-3.0-only
// temperature digits and leading blades for the four thermal scales
#ifndef APPS_ENGINE_TEMPERATURES_BARS_HPP
#define APPS_ENGINE_TEMPERATURES_BARS_HPP
#include "apps/engine-temperatures/thermal.hpp"
#include "platform/sport-page/dial.hpp"

namespace sport_page {
struct ThermalPanel : Thermal<240> {
    explicit ThermalPanel(bool f) : Thermal<240>(f) {}

    State row(unsigned index, int degrees, bool valid, int red) {
        const State state = status(degrees, valid, red);
        const unsigned glyphs = state == hot ? 55124 : state == warming ? 55112 : 55100;
        const unsigned model = 221 + index * 4;
        number(model, glyphs, 3, shown(degrees), valid, model+3);
        at(model+3) += 55136 + 3*fahrenheit - (glyphs+12);
        const unsigned lit = valid ? level(degrees-40, 120, 36) : 0;
        for (unsigned i = 0; i < 6; ++i) at(202+6*index+i) = dial::image(55010, i, lit);
        return state;
    }

    State engine(const SportData& data, uint64_t = 0) {
        const State water = row(0, data.coolant, data.valid & SPORT_COOLANT, coolant_hot);
        const State oil = row(1, data.oil, data.valid & SPORT_OIL, oil_hot);
        const State state = engineState(water, oil);
        at(220) = 55174 + state;
        return state;
    }

    void diagnostics(const Sample& air, const Sample& gearbox) {
        row(2, gearbox.value, gearbox.stamp != 0, gearbox_hot);
        number(233, air.stamp && air.value >= air_hot ? 55162 : 55150, 3, shown(air.value), air.stamp != 0);
        const unsigned lit = air.stamp ? level(air.value, 90, 30) : 0;
        for (unsigned i = 0; i < 5; ++i) at(236+i) = dial::image(55058, i, lit);
    }
};
}
#endif
