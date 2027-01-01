// SPDX-License-Identifier: GPL-3.0-only
// one look at the engine and the scales that every style shares
#ifndef APPS_MODO_SOVIETICO_READINGS_HPP
#define APPS_MODO_SOVIETICO_READINGS_HPP
#include "apps/modo-sovietico/health/health.h"
#include "apps/modo-sovietico/oil/oil.hpp"
#include "platform/sport-page/convert.hpp"
#include "platform/sport-page/units.hpp"

namespace sport_page {
struct Readings {
    HealthState health;
    SportData engine;
    oil::View pressure;
};

// the ends of the engine speed and torque bars, which keep their metric ranges in every unit
enum { rpm_end = 8000, nm_end = 700 };

struct TemperatureScale {
    HealthChannel channel;
    int low, working, limit;
};

inline const TemperatureScale& temperature_scale(unsigned i) {
    static const TemperatureScale scales[] = {
#define SCALE(channel, label, low, working, limit) {channel, low, working, limit},
#include "apps/modo-sovietico/scales.inc"
#undef SCALE
    };
    return scales[i];
}

// boost, rail and lambda in the order of the page; rail pressure stays in bar, as psi would need a fifth digit
inline HealthChannel compared(unsigned row) { return HealthChannel(2 * row); }

// hundredths of a bar in hundredths of a psi
inline int shown(unsigned row, int value, const units::Choice& unit) {
    return row == 0 && unit.psi ? units::scaled(value, 145038, 10000) : value;
}
}
#endif
