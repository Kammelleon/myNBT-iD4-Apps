// SPDX-License-Identifier: GPL-3.0-only
// the words and bars of the Classic page in both unit systems, with warnings and without readings
#include "apps/modo-sovietico/classic/classic.hpp"
#include "apps/modo-sovietico/test_readings.hpp"
#include <assert.h>

using namespace sport_page;
#define DEGREE "\xB0"

static void reads(const Models& m, unsigned start, const char* const* expected, unsigned count) {
    for (unsigned i = 0; i < count; ++i) {
        if (strcmp(m.texts[start + i], expected[i])) printf("%u: %s\n", start + i, m.texts[start + i]);
        assert(!strcmp(m.texts[start + i], expected[i]));
    }
}

static void metric() {
    Models m;
    m.select(test::sample(), test::choice(false));
    const char* const words[] = {"Boost", "Rail", "Lambda", "1.21", "181", "0.84", "bar", "bar", "1.25", "190", "0.83",
        "", "", "", "Target", "Charge air", "Oil", "Coolant", "42", "108", "96", DEGREE "C", DEGREE "C", DEGREE "C",
        "", "", "", "Oil pressure", "Lowest", "Highest", "3.6", "1.8", "10.4", "bar", "4600", "118", "480", "rpm",
        "km/h", "Nm"};
    assert(sizeof words / sizeof *words == Models::words && m.start == 31 && m.count == 15 && m.text_start == 46);
    reads(m, 0, words, Models::words);
    const unsigned ids[] = {55067, 55181, 55100, 55217, 55033, 55144};
    for (unsigned i = 0; i < m.count; ++i) assert(m.ids[i] == (i < 6 ? ids[i] : 63533));
}

static void imperial() {
    Readings r = test::sample();
    const SportData hot = {900, 100, -35, 117, 150, SPORT_ALL};
    r.engine = hot;
    health_sample(&r.health, &hot, 1000);
    const int values[][2] = {{HEALTH_BOOST, 80 * 256}, {HEALTH_RAIL, 205 * 200}, {HEALTH_BOOST_TARGET, 65535},
                             {HEALTH_CHARGE, 240}};
    for (unsigned i = 0; i < 4; ++i) assert(health_value(&r.health, values[i][0], values[i][1], 1000));
    Models m;
    m.select(r, test::choice(true));
    const char* const compared[] = {"", "205", "0.84", "psi", "bar", "23", "190", "0.83", "-2.90", "", "", "MAX"};
    reads(m, Models::actual, compared, 12);
    const char* const heat[] = {"", "", "", DEGREE "F", DEGREE "F", DEGREE "F", "140", "302", "243"};
    reads(m, Models::temperatures, heat, 9);
    const char* const rest[] = {"53", "26", "150", "psi", "900", "62", "-26", "rpm", "mph", "lb-ft"};
    reads(m, Models::oil_values, rest, 10);
    assert(m.at(31) == 55000 && m.at(33) == 55110);
}

static void missing() {
    Models m;
    m.select(Readings(), test::choice(false));
    const unsigned values[] = {3, 4, 5, 8, 9, 10, 18, 19, 20, 30, 31, 32, 34, 35, 36};
    for (unsigned i = 0; i < sizeof values / sizeof *values; ++i) assert(!strcmp(m.texts[values[i]], "-"));
    for (unsigned i = 0; i < 3; ++i) assert(m.at(31 + 2 * i) == 55000 && m.at(32 + 2 * i) == 55111);
}

int main() {
    metric();
    imperial();
    missing();
    puts("Modo Sovietico classic verified");
}
