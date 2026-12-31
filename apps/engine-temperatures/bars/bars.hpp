// SPDX-License-Identifier: GPL-3.0-only
// temperature digits and leading blades for the four thermal scales
#ifndef APPS_ENGINE_TEMPERATURES_BARS_HPP
#define APPS_ENGINE_TEMPERATURES_BARS_HPP
#include "apps/engine-temperatures/thermal.hpp"
#include "platform/sport-page/dial.hpp"

namespace sport_page {
enum { fan_model = manual_gearbox ? 233 : 241, fan_label = fan_model + 3 };

struct ThermalPanel : Thermal<fan_label> {
    explicit ThermalPanel(bool f) : Thermal<fan_label>(f) {}

    void fan(const Sample& percent, bool present) { fanReading(fan_model, 55178, 55190, percent, present); }

    void bar(unsigned index, unsigned glyphs, int degrees, bool valid, int low, int span) {
        const unsigned model = 221 + index * 4;
        number(model, glyphs, 3, shown(degrees), valid, model+3);
        at(model+3) += 55136 + 3*fahrenheit - (glyphs+12);
        const unsigned lit = valid ? level(degrees-low, span, 36) : 0;
        for (unsigned i = 0; i < 6; ++i) at(202+6*index+i) = dial::image(55010, i, lit);
    }

    State row(unsigned index, int degrees, bool valid, int red) {
        const State state = status(degrees, valid, red, warmFrom(index));
        bar(index, state == hot ? 55124 : state == warming ? 55112 : 55100, degrees, valid, 40, 120);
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
        const bool red = air.stamp && air.value >= air_hot;
        if (manual_gearbox) return bar(2, red ? 55124 : 55100, air.value, air.stamp != 0, 0, 90);
        row(2, gearbox.value, gearbox.stamp != 0, gearbox_hot);
        number(233, red ? 55162 : 55150, 3, shown(air.value), air.stamp != 0);
        const unsigned lit = air.stamp ? level(air.value, 90, 30) : 0;
        for (unsigned i = 0; i < 5; ++i) at(236+i) = dial::image(55058, i, lit);
    }
};
}
#endif
