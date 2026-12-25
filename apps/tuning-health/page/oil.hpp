// SPDX-License-Identifier: GPL-3.0-only
// the Health readings with the oil temperature of the engine's own sensor
#ifndef APPS_TUNING_HEALTH_PAGE_OIL_HPP
#define APPS_TUNING_HEALTH_PAGE_OIL_HPP
#include "apps/tuning-health/health/health.h"
#include "platform/sport-page/oil_sensor.hpp"

namespace sport_page {
// the sensor keeps its own expiry, so its reading counts as one of this moment
inline HealthState withOil(HealthState state, const OilSensor& sensor) {
    if (!sensor.decides()) return state;
    HealthValue& oil = state.values[HEALTH_OIL];
    oil = HealthValue();
    oil.stamp_ms = state.now_ms;
    oil.units = sensor.sample().value;
    oil.valid = sensor.sample().stamp != 0;
    return state;
}
}
#endif
