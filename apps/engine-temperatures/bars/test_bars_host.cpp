// SPDX-License-Identifier: GPL-3.0-only
// verify temperature models across warning thresholds, unit changes and missing data
#include "platform/sport-page/sport-page.hpp"
#include "apps/engine-temperatures/bars/bars.hpp"
#include <assert.h>

using namespace sport_page;

static void band(const unsigned* ids, unsigned base, unsigned sectors, unsigned lit) {
    for (unsigned i = 0; i < sectors; ++i)
        assert(ids[i] == base + 8*i + (lit > 6*i+6 ? 7 : lit > 6*i ? lit-6*i : 0));
}

static void sample() {
    ThermalPanel panel(false);
    const unsigned* ids = panel.ids;
    assert(panel.start == 200 && panel.count == 52);
    SportData data = {0, 0, 0, 96, 108, SPORT_OIL | SPORT_COOLANT};
    Sample air = {1000, 38}, box = {1000, 84};
    panel.engine(data);
    panel.diagnostics(air, box);
    panel.trend(1000);
    panel.clockDigits(-1);
    band(ids+2, 55010, 6, 17);
    band(ids+8, 55010, 6, 20);
    band(ids+14, 55010, 6, 13);
    band(ids+47, 55058, 5, 13);
    const unsigned digits[] = {55109, 55106, 55111, 55137, 55101, 55100, 55108, 55138,
                               55108, 55104, 55111, 55137, 55158, 55153, 55161};
    assert(!memcmp(ids+32, digits, sizeof digits) && ids[20] == 55176);
    panel.engine(SportData());
    panel.diagnostics(Sample(), Sample());
    band(ids+2, 55010, 6, 0);
    band(ids+47, 55058, 5, 0);
    assert(ids[0] == 55000 && ids[1] == 55002 && ids[20] == 55174 && ids[21] == 55209);
    assert(ids[32] == 55110 && ids[35] == 55136 && ids[44] == 55160 && ids[31] == 55227);
}

int main() {
    sample();
    ThermalPanel panel(true);
    SportData data = {0, 0, 0, 78, 79, SPORT_OIL | SPORT_COOLANT};
    assert(panel.engine(data) == ThermalPanel::warming);
    assert(panel.at(200) == 55001 && panel.at(201) == 55003);
    assert(panel.at(232) == 55113 && panel.at(233) == 55119 && panel.at(234) == 55114);
    assert(panel.at(235) == 55141 && panel.at(236) == 55101);
    data.coolant = 118;
    data.oil = 151;
    assert(panel.engine(data) == ThermalPanel::hot);
    assert(panel.at(232) == 55126 && panel.at(236) == 55127);
    Sample air = {1, 65}, box = {1, 121};
    panel.diagnostics(air, box);
    assert(panel.at(240) == 55126 && panel.at(244) == 55171);
    panel.trend(40);
    panel.clockDigits(61);
    assert(panel.at(231) == 55354 && panel.at(228) == 55219 && panel.at(230) == 55214);
    assert(panel.at(221) == 55200 && panel.at(223) == 55211 && panel.at(224) == 55200);
}
