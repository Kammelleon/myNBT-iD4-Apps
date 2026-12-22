// SPDX-License-Identifier: GPL-3.0-only
// the words and gauges of the Classic page: units, scale ends, missing data and temperatures that are too high
#include "apps/boost-sport/classic/classic.hpp"
#include <assert.h>

using sport_page::Models;
using sport_page::Scales;

static void reads(const Models& m, unsigned first, const char* const* texts, unsigned count) {
    for (unsigned i = 0; i < count; ++i) {
        const char* const shown = m.texts[first + i];
        if (strcmp(shown, texts[i])) printf("%u: %s instead of %s\n", first + i, shown, texts[i]);
        assert(!strcmp(shown, texts[i]));
    }
}

static void metric(const Scales& scales) {
    Models m;
    const SportData d = {4600, 118, 480, 92, 101, 31};
    m.select(d, scales, units::metric_units());
    const char* const texts[] = {"0", "2", "4", "6", "8", "0", "200", "400", "600", "800", "4600", "480",
        "rpm", "Nm", "Engine speed", "Torque", "Speed", "Coolant", "Oil", "118", "92", "101", "km/h",
        "\xB0" "C", "\xB0" "C", "", ""};
    reads(m, 0, texts, Models::words);
    // 4600 of 8000 lights 28 of 48 steps: four sectors, then four steps of the fifth with the pointer
    assert(m.at(36) == 55001 + 3*8 + 7 && m.at(37) == 55001 + 4*8 + 4 && m.at(38) == 55001 + 5*8);
}

static void imperial(Scales& scales) {
    Models m;
    const units::Choice all = {true, true, true, true, units::mpg_us};
    const SportData d = {900, 100, -35, 117, 150, 31};
    m.select(d, scales, all);
    const char* const texts[] = {"0", "150", "300", "450", "600", "900", "-26", "rpm", "lb-ft"};
    reads(m, Models::torque_scale, texts, 9);
    const char* const rows[] = {"62", "", "", "mph", "\xB0" "F", "\xB0" "F", "243", "302"};
    reads(m, Models::values, rows, 8);
    // below zero the pointer rests at the start
    assert(m.at(41) == 55001 + 64 && m.at(42) == 55001 + 8);
    assert(scales.select(6000, 500));
    m.select(d, scales, units::metric_units());
    const char* const small[] = {"0", "1.5", "3", "4.5", "6", "0", "150", "300", "450", "600"};
    reads(m, 0, small, 10);
}

static void missing(const Scales& scales) {
    Models m;
    m.select(SportData(), scales, units::metric_units());
    const char* const texts[] = {"-", "-"}, *const rows[] = {"-", "-", "-"};
    reads(m, Models::rpm_value, texts, 2);
    reads(m, Models::values, rows, 3);
    for (unsigned i = 0; i < 8; ++i) assert(m.at(33 + i) == 55001 + 8*i && m.at(41 + i) == 55001 + 8*i);
}

int main() {
    Scales scales;
    assert(scales.select(8000, 700) && scales.nm == 800 && !scales.select(5000, 700));
    metric(scales);
    missing(scales);
    imperial(scales);
    puts("Classic words, units and gauges passed");
}
