// SPDX-License-Identifier: GPL-3.0-only
// the temperature screen in Fahrenheit
#include "apps/engine-temperatures/page/temperatures.hpp"
#include "platform/sport-page/cds.hpp"
#include <assert.h>

const sport_page::Files sport_page::files = SPORT_PAGE_FILES(".", "lib.so", "want", "did", "loaded",
                                                              "temperatures.log", "reader.log", "TEST");
using namespace sport_page;

struct View : Temperatures {
    unsigned ids[max_images];
    void show(uint64_t ms, SportData data = SportData()) {
        expire(ms);
        select(data, ids);
    }
};

// the same Celsius readings in Fahrenheit; the bars and warnings do not move
int main() {
    View v;
    const units::Car car = {1, 1, 2, 1, 1, true};
    v.units(units::resolve(units::automatic, car));
    SportData d = {0, 0, 0, 96, 108, SPORT_COOLANT | SPORT_OIL};
    for (unsigned i = 0; i <= 10; ++i) {
        v.didReply(1, i == 10 ? 100 : 98, 1000+3000*i);
        v.show(1000+3000*i, d);
    }
    assert(v.ids[0] == 55352 && v.ids[35] == 55353 && v.ids[31] == 55354 && v.ids[27] == 55224);
    assert(v.ids[1] == 55006 && v.ids[2] == 55001 && v.ids[3] == 55003 && v.ids[5] == 55064);
    assert(v.ids[6] == 55007 && v.ids[7] == 55003 && v.ids[8] == 55003 && v.ids[20] == 55043);
    d.coolant = -40;
    v.show(32000, d);
    assert(v.ids[1] == 55001 && v.ids[2] == 55005 && v.ids[3] == 55011);
    v.units(units::resolve(units::metric, car));
    v.show(32000, d);
    assert(v.ids[0] == 55000 && v.ids[35] == 55228 && v.ids[31] == 55226);
    v.show(37001, d);
    assert(v.ids[31] == 55227);
    v.didReply(1, 105, 38000);
    v.show(38000, d);
    assert(v.ids[31] == 55227);
    puts("Temperatures in Fahrenheit passed");
}
