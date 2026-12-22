// SPDX-License-Identifier: GPL-3.0-only
// temperature digits, blade levels and engine state
#ifndef APPS_ENGINE_TEMPERATURES_GAUGES_HPP
#define APPS_ENGINE_TEMPERATURES_GAUGES_HPP
#include "apps/engine-temperatures/thermal.hpp"
#include "platform/sport-page/dial.hpp"

namespace sport_page {
struct ThermalPanel : Thermal<245> {
    explicit ThermalPanel(bool f) : Thermal<245>(f) {}

    State row(unsigned index, int degrees, bool valid, int red) {
        const State state = status(degrees, valid, red);
        centered(220 + index * 5, state == hot ? 55096 : state == warming ? 55108 : 55084, 3, shown(degrees), valid);
        const unsigned lit = valid ? level(degrees-40, 120, 6 * dial::blades) : 0;
        for (unsigned i = 0; i < 6; ++i) at(202 + index * 6 + i) = dial::image(55004, i, lit);
        return state;
    }

    State engine(const SportData& data, uint64_t = 0) {
        const State water = row(0, data.coolant, data.valid & SPORT_COOLANT, coolant_hot);
        const State oil = row(1, data.oil, data.valid & SPORT_OIL, oil_hot);
        const State state = engineState(water, oil);
        at(245) = 55168 + state;
        return state;
    }

    void diagnostics(const Sample& air, const Sample& gearbox) {
        row(2, gearbox.value, gearbox.stamp != 0, gearbox_hot);
        const bool red = air.stamp && air.value >= air_hot;
        number(239, red ? 55132 : 55120, 3, shown(air.value), air.stamp != 0);
        number(242, red ? 55156 : 55144, 3, shown(air.value), air.stamp != 0);
        const unsigned lit = air.stamp ? level(air.value, 90, 4 * dial::blades) : 0;
        for (unsigned i = 0; i < 4; ++i) at(235+i) = dial::image(55052, i, lit);
    }
};
}
#endif
