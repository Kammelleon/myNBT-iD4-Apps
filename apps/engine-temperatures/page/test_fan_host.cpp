// SPDX-License-Identifier: GPL-3.0-only
// the engine's electric fan: what is asked for and what the Basic style shows
#include "apps/engine-temperatures/page/temperatures.hpp"
#include <assert.h>

const sport_page::Files sport_page::files = SPORT_PAGE_FILES(".", "lib.so", "want", "did", "loaded",
                                                              "temperatures.log", "reader.log", "TEST");
using namespace sport_page;

struct View : Temperatures {
    unsigned ids[max_images];
    explicit View(const char* fan) {
        char text[200];
        snprintf(text, sizeof text, "12 580F 1 0.75 1 -48 0\n18 DA12 2 1 1 -48 1\n-\n%s\n", fan);
        TempChannels table;
        assert(sport::parseChannels(text, table.scales, TempChannels::count));
        table.loaded = true;
        useChannels(table);
    }
    bool shows(uint64_t ms, unsigned units, unsigned tens, unsigned hundreds, unsigned label) {
        expire(ms);
        select(SportData(), ids);
        const unsigned* at = ids + (fan_model - 200);
        return at[0] == 55199 + units && at[1] == 55199 + tens && at[2] == 55199 + hundreds && at[3] == label;
    }
};

int main() {
    enum { dash = 10, none = 11, label = 55355, empty = 55356, bit = 1 << TempChannels::fan };
    View petrol("12 587F 1 0.390625 1 0 0"), diesel("12 4A98 2 0.001526 1 0 0 list"), lacks("-");
    assert((petrol.wantedDids(1000) & bit) && !(lacks.wantedDids(1000) & bit));
    assert(petrol.shows(1000, dash, none, none, label) && lacks.shows(1000, none, none, none, empty));
    petrol.didReply(TempChannels::fan, 0x29, 1500);
    assert(petrol.shows(1500, 6, 1, none, label) && petrol.shows(7501, dash, none, none, label));
    petrol.didReply(TempChannels::fan, 0, 8000);
    assert(petrol.shows(8000, 0, none, none, label));
    petrol.didReply(TempChannels::fan, 255, 8100);
    assert(petrol.shows(8100, 0, 0, 1, label));
    diesel.didReply(TempChannels::fan, 32768, 1500);
    assert(diesel.shows(1500, 0, 5, none, label));
    // a control unit that refuses it takes the label away as well
    petrol.didRefused(TempChannels::fan);
    assert(petrol.shows(8200, none, none, none, empty) && !(petrol.wantedDids(8200) & bit));
    puts("Temperatures fan passed");
}
