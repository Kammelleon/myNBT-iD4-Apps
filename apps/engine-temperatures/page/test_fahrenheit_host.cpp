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
    void empty() {
        unsigned expected[max_images];
        blank(expected);
        assert(!memcmp(expected, ids, count()*sizeof(unsigned)));
    }
};

// the same Celsius readings in Fahrenheit; the blades and warnings do not move
int main() {
    View v;
    units::Choice choice = units::metric_units();
    choice.fahrenheit = true;
    v.units(choice);
    SportData d = {0, 0, 0, 96, 108, SPORT_COOLANT | SPORT_OIL};
    for (unsigned i = 0; i <= 10; ++i) {
        v.didReply(1, i == 10 ? 100 : 98, 1000+3000*i);
        v.show(1000+3000*i, d);
    }
    assert(v.ids[0] == 55001 && v.ids[1] == 55003 && v.ids[56] == 55200 && v.ids[52] == 55197);
    assert(v.ids[20] == 55086 && v.ids[21] == 55084 && v.ids[22] == 55089 && v.ids[4] == 55025);
    assert(v.ids[25] == 55086 && v.ids[26] == 55086 && v.ids[27] == 55090 && v.ids[45] == 55170);
    d.coolant = -40;
    v.show(32000, d);
    assert(v.ids[20] == 55118 && v.ids[21] == 55112 && v.ids[22] == 55108);
    v.units(units::metric_units());
    v.show(32000, d);
    assert(v.ids[0] == 55000 && v.ids[1] == 55002 && v.ids[56] == 55199);
    puts("Temperatures in Fahrenheit passed");
}
