// SPDX-License-Identifier: GPL-3.0-only
// verify Health values, warning thresholds and independent bar and tick positions
#include "apps/tuning-health/style.hpp"
#include <assert.h>

using namespace sport_page;

static void reads(const Models& m, unsigned start, const char* const* expected, unsigned count) {
    for (unsigned i = 0; i < count; ++i) assert(!strcmp(m.texts[start + i], expected[i]));
}

static void sample(HealthState& state) {
    const int raw[] = {221*256, 225*256, 181*200, 190*200, 3441, 3400, 42*4, 100*256};
    for (unsigned i = 0; i < HEALTH_OIL; ++i) assert(health_value(&state, i, raw[i], 1000));
    const SportData engine = {0, 0, 0, 92, 101, SPORT_COOLANT | SPORT_OIL};
    health_sample(&state, &engine, 1000);
}

static void readings(Models& m, HealthState& state) {
    sample(state);
    m.select(state, units::metric_units());
    const char* const words[] = {"Boost", "Rail", "Lambda", "1.21", "181", "0.84", "bar", "bar", "1.25", "190", "0.83",
        "", "", "", "Target", "", "Charge air", "Engine oil", "Coolant", "42", "101", "92",
        "\xB0" "C", "\xB0" "C", "\xB0" "C", "", "", ""};
    reads(m, 0, words, Models::words);
    const unsigned ids[] = {55067, 55181, 55100, 55217, 55033, 55144};
    for (unsigned i = 0; i < 6; ++i) assert(m.ids[i] == ids[i]);
    for (unsigned i = 6; i < Models::count; ++i) assert(m.ids[i] == 63533);

    const units::Car car = {1, 1, 1, 1, 3, true};
    m.select(state, units::resolve(units::automatic, car));
    const char* const psi[] = {"18", "181", "0.84", "psi", "bar", "18"};
    reads(m, Models::actual, psi, 6);
    assert(!strcmp(m.texts[Models::temperatures], "42"));
    for (unsigned i = 0; i < 6; ++i) assert(m.ids[i] == ids[i]);
}

static void warnings(Models& m, HealthState& state) {
    const SportData engine = {0, 0, 0, 117, 150, SPORT_COOLANT | SPORT_OIL};
    health_sample(&state, &engine, 1200);
    assert(health_value(&state, HEALTH_CHARGE, 60*4, 1200));
    assert(health_value(&state, HEALTH_BOOST_TARGET, 65535, 1200));
    assert(health_value(&state, HEALTH_BOOST, 80*256, 1200));
    assert(health_value(&state, HEALTH_RAIL, 205*200, 1200));
    assert(health_value(&state, HEALTH_LAMBDA, 4096, 1200));
    m.select(state, units::resolve(units::imperial, units::Car()));
    const char* const actual[] = {"", "205", "", "psi", "bar", "23", "190", "0.83",
                                  "-2.90", "", "1.00", "Target", "MAX"};
    const char* const heat[] = {"", "", "", "\xB0" "F", "\xB0" "F", "\xB0" "F", "140", "302", "243"};
    reads(m, Models::actual, actual, 13);
    reads(m, Models::temperatures, heat, 9);
    assert(m.at(31) == 55000 && m.at(33) == 55110);
    assert(health_value(&state, HEALTH_RAIL, 205*200 + 1, 1201));
    m.select(state, units::metric_units());
    assert(!strcmp(m.texts[Models::warnings + 1], "205") && !*m.texts[Models::actual + 1]);
}

static void missing(Models& m, HealthState& state) {
    health_refuse(&state, HEALTH_AMBIENT);
    health_refuse(&state, HEALTH_RAIL_TARGET);
    health_refuse(&state, HEALTH_CHARGE);
    m.select(state, units::metric_units());
    assert(!*m.texts[Models::ceiling] && !strcmp(m.texts[Models::temperatures], "-"));
    assert(m.at(31) == 55000 && m.at(32) == 55111 && m.at(33) == 55110 && m.at(34) == 55111);
    health_sample(&state, 0, 60000);
    m.select(state, units::metric_units());
    for (unsigned i = 0; i < 3; ++i) {
        assert(!strcmp(m.texts[Models::actual+i], "-") && !strcmp(m.texts[Models::targets+i], "-"));
        assert(!strcmp(m.texts[Models::temperatures+i], "-") && !*m.texts[Models::hot+i]);
        assert(!*m.texts[Models::warnings+i] && m.at(31 + 2*i) == 55000 && m.at(32 + 2*i) == 55111);
    }
}

static void diesel() {
    Models m;
    HealthState state = HealthState();
    sample(state);
    state.diesel = 1;
    assert(health_value(&state, HEALTH_RAIL, 1180*200, 1000));
    assert(health_value(&state, HEALTH_RAIL_TARGET, 1250*200, 1000));
    assert(health_value(&state, HEALTH_LAMBDA, 7578, 1000));
    health_refuse(&state, HEALTH_LAMBDA_TARGET);
    m.select(state, units::metric_units());
    const char* const words[] = {"1.21", "1180", "1.85", "bar", "bar", "1.25", "1250", "", "", "", ""};
    reads(m, Models::actual, words, 11);
    assert(m.at(31) == 55044 && m.at(33) == 55052 && m.at(34) == 55167 && m.at(35) == 55031 && m.at(36) == 55111);
}

int main() {
    diesel();
    Models m;
    HealthState state = HealthState();
    readings(m, state);
    warnings(m, state);
    missing(m, state);
    for (int i = 0; i <= 110; ++i) {
        m.slider(31, 55000, i, true, i, true, 0, 110);
        assert(m.at(31) == unsigned(55000+i) && m.at(32) == unsigned(55112+i));
    }
    puts("Classic Health readings passed");
}
