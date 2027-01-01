// SPDX-License-Identifier: GPL-3.0-only
// for the tests of the styles: one look at a warm engine under load
#ifndef APPS_MODO_SOVIETICO_TEST_READINGS_HPP
#define APPS_MODO_SOVIETICO_TEST_READINGS_HPP
#include "apps/modo-sovietico/readings.hpp"
#include <assert.h>

namespace sport_page {
namespace test {
inline oil::Value known(int number) {
    const oil::Value v = {number, true};
    return v;
}

inline units::Choice choice(bool imperial) {
    return units::resolve(imperial ? units::imperial : units::metric, units::Car());
}

inline Readings sample() {
    Readings r = Readings();
    const int values[] = {221 * 256, 225 * 256, 181 * 200, 190 * 200, 3441, 3400, 42 * 4, 100 * 256};
    for (unsigned i = 0; i < HEALTH_OIL; ++i) assert(health_value(&r.health, i, values[i], 1000));
    const SportData engine = {4600, 118, 480, 96, 108, SPORT_ALL};
    r.engine = engine;
    health_sample(&r.health, &engine, 1000);
    r.pressure.now = known(364);
    r.pressure.lowest = known(182);
    r.pressure.highest = known(1036);
    return r;
}
}
}
#endif
