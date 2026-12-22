// SPDX-License-Identifier: GPL-3.0-only
// verify temperature models across warning thresholds, unit changes and missing data
#include "platform/sport-page/sport-page.hpp"
#include "apps/engine-temperatures/style.hpp"
#include <assert.h>

using namespace sport_page;

static void band(const unsigned* ids, unsigned base, unsigned sectors, unsigned lit) {
    for (unsigned i = 0; i < sectors; ++i)
        assert(ids[i] == base + 8*i + (lit > 6*i+6 ? 7 : lit > 6*i ? lit-6*i : 0));
}

static void sample() {
    ThermalPanel panel(units::resolve(units::metric, units::Car()).fahrenheit);
    const unsigned* ids = panel.ids;
    assert(panel.start == 200 && panel.count == 41);
    SportData data = {0, 0, 0, 96, 108, SPORT_OIL | SPORT_COOLANT};
    Sample air = {1000, 38}, box = {1000, 84};
    panel.engine(data);
    panel.diagnostics(air, box);
    band(ids+2, 55010, 6, 17);
    band(ids+8, 55010, 6, 20);
    band(ids+14, 55010, 6, 13);
    band(ids+36, 55058, 5, 13);
    const unsigned digits[] = {55109, 55106, 55111, 55137, 55101, 55100, 55108, 55138,
                               55108, 55104, 55111, 55137, 55158, 55153, 55161};
    assert(!memcmp(ids+21, digits, sizeof digits) && ids[20] == 55176);
    panel.engine(SportData());
    panel.diagnostics(Sample(), Sample());
    band(ids+2, 55010, 6, 0);
    band(ids+36, 55058, 5, 0);
    assert(ids[0] == 55000 && ids[1] == 55002 && ids[20] == 55174);
    assert(ids[21] == 55110 && ids[24] == 55136 && ids[33] == 55160);
}

int main() {
    sample();
    const units::Car car = {1, 1, 2, 1, 1, true};
    ThermalPanel panel(units::resolve(units::imperial, units::Car()).fahrenheit);
    SportData data = {0, 0, 0, 78, 79, SPORT_OIL | SPORT_COOLANT};
    assert(panel.engine(data) == ThermalPanel::warming);
    assert(panel.at(200) == 55001 && panel.at(201) == 55003);
    assert(panel.at(221) == 55113 && panel.at(222) == 55119 && panel.at(223) == 55114);
    assert(panel.at(224) == 55141 && panel.at(225) == 55101);
    panel.fahrenheit = units::resolve(units::automatic, car).fahrenheit;
    data.coolant = 118;
    data.oil = 151;
    assert(panel.engine(data) == ThermalPanel::hot);
    assert(panel.at(221) == 55126 && panel.at(225) == 55127);
    Sample air = {1, 65}, box = {1, 121};
    panel.diagnostics(air, box);
    assert(panel.at(229) == 55126 && panel.at(233) == 55171);
}
