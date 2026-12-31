// SPDX-License-Identifier: GPL-3.0-only
// verify temperature words, states and pointers in both units
#include "apps/engine-temperatures/style.hpp"
#include <assert.h>

using namespace sport_page;

static void reads(const ThermalPanel& panel, unsigned first, const char* const* expected, unsigned count) {
    for (unsigned i = 0; i < count; ++i) assert(!strcmp(panel.texts[first + i], expected[i]));
}

static void metric(ThermalPanel& panel) {
    const SportData data = {0, 0, 0, 92, 101, SPORT_COOLANT | SPORT_OIL};
    const Sample air = {1000, 38}, gearbox = {1000, 84};
    panel.engine(data, 1000);
    panel.diagnostics(air, gearbox);
    const unsigned* ids = panel.ids;
    const char* const scale[] = {"40", "70", "100", "130", "160"};
    for (unsigned i = 0; i < 3; ++i) reads(panel, 5*i, scale, 5);
    const char* const words[] = {"92", "101", "84", "\xB0" "C", "\xB0" "C", "\xB0" "C", "Coolant", "Engine oil",
                                "Gearbox", "Charge air", "38 \xB0" "C", "Engine", "Ready", "", "", "", ""};
    reads(panel, 15, words, 17);
    assert(ids[6] == 55001 + 24 + 3 && ids[14] == 55001 + 24 + 6 && ids[21] == 55001 + 16 + 6);
}

static void warnings(ThermalPanel& panel) {
    const units::Car car = {1, 1, 2, 1, 1, true};
    panel.fahrenheit = units::resolve(units::automatic, car).fahrenheit;
    SportData data = {0, 0, 0, 118, 151, SPORT_COOLANT | SPORT_OIL};
    const Sample air = {2000, 65}, gearbox = {2000, 121};
    panel.diagnostics(air, gearbox);
    panel.engine(data, 2000);
    const char* const scale[] = {"100", "160", "220", "280", "340"};
    const char* const values[] = {"", "", "", "\xB0" "F"};
    const char* const hot[] = {"", "Engine", "Hot", "244", "304", "250", "149 \xB0" "F"};
    reads(panel, 0, scale, 5);
    reads(panel, 15, values, 4);
    reads(panel, 25, hot, 7);
    data.coolant = -40;
    data.oil = 150;
    panel.engine(data, 2000);
    assert(panel.ids[3] == 55065 && !strcmp(panel.texts[15], "-40") && !strcmp(panel.texts[27], "Warming"));
    panel.diagnostics(Sample(), Sample());
    assert(!strcmp(panel.texts[17], "-") && !strcmp(panel.texts[25], "- \xB0" "F"));
    for (unsigned i = 0; i < 4; ++i) assert(!*panel.texts[28 + i]);
}

int main() {
    ThermalPanel panel(false);
    assert(panel.start == 31 && panel.count == 27 && panel.text_start == 58 && panel.words == 33);
    metric(panel);
    warnings(panel);
    const Sample fan = {3000, 35};
    panel.fan(fan, true);
    assert(!strcmp(panel.texts[32], "Fan 35 %"));
    panel.fan(Sample(), true);
    assert(!strcmp(panel.texts[32], "Fan"));
    panel.fan(Sample(), false);
    assert(!*panel.texts[32]);
    panel.engine(SportData(), 0);
    assert(!strcmp(panel.texts[27], "-"));
    for (unsigned i = 0; i < 24; ++i) assert(panel.ids[3+i] == 55001 + 8*(i%8));
    puts("Classic temperature readings passed");
}
