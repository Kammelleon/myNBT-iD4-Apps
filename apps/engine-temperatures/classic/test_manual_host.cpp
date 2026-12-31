// SPDX-License-Identifier: GPL-3.0-only
// Classic for a manual gearbox: charge air on the third gauge and only the engine below
#define MANUAL_GEARBOX
#include "apps/engine-temperatures/classic/classic.hpp"
#include <assert.h>

using namespace sport_page;

static void reads(const ThermalPanel& panel, unsigned first, const char* const* words, unsigned count) {
    for (unsigned i = 0; i < count; ++i) assert(!strcmp(panel.texts[first + i], words[i]));
}

int main() {
    ThermalPanel panel(false);
    assert(panel.start == 31 && panel.count == 28 && panel.text_start == 59 && panel.words == 30);
    const SportData data = {0, 0, 0, 92, 101, SPORT_COOLANT | SPORT_OIL};
    Sample air = {1000, 50}, gearbox = {1000, 84};
    panel.engine(data, 1000);
    panel.diagnostics(air, gearbox);
    const char* const words[] = {"0", "25", "50", "75", "100", "92", "101", "50", "\xB0" "C", "\xB0" "C", "\xB0" "C",
                                "Coolant", "Engine oil", "Charge air", "Engine", "Ready", "", "", ""};
    reads(panel, 10, words, 19);
    assert(panel.at(31) == 55500 && panel.at(33) == 55500 && panel.at(58) == 63533);
    assert(panel.at(53) == 55501 + 24 + 6 && panel.at(54) == 55501 + 32);
    air.value = 65;
    panel.fahrenheit = true;
    panel.engine(data, 1000);
    panel.diagnostics(air, Sample());
    const char* const imperial[] = {"40", "80", "120", "160", "200"};
    reads(panel, 10, imperial, 5);
    assert(!*panel.texts[17] && !strcmp(panel.texts[28], "149") && !strcmp(panel.texts[25], "Ready"));
    panel.diagnostics(Sample(), gearbox);
    assert(!strcmp(panel.texts[17], "-") && !*panel.texts[28]);
}
