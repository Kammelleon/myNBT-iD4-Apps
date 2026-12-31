// SPDX-License-Identifier: GPL-3.0-only
// the page for a manual gearbox never asks the gearbox, whatever the channels file says
#define MANUAL_GEARBOX
#include "apps/engine-temperatures/page/temperatures.hpp"
#include <assert.h>

const sport_page::Files sport_page::files = SPORT_PAGE_FILES(".", "lib.so", "want", "did", "loaded",
                                                              "temperatures.log", "reader.log", "TEST");
using namespace sport_page;

int main() {
    Temperatures page;
    unsigned ids[max_images];
    assert(page.wantedDids(1000) == 1u << TempChannels::air);
    page.didReply(TempChannels::gearbox, 132, 1000);
    page.didReply(TempChannels::air, 115, 1000);
    page.expire(1000);
    page.select(SportData(), ids);
    assert(ids[0] == 55500 && ids[11] == 55009 && ids[12] == 55004);

    TempChannels all;
    all.loaded = true;
    for (unsigned i = 0; i < TempChannels::count; ++i) all.scales[i].present = true;
    page.useChannels(all);
    assert(page.wantedDids(60000) == (1u << TempChannels::air | 1u << TempChannels::oil | 1u << TempChannels::fan));
    page.blank(ids);
    assert(ids[0] == 55500 && ids[11] == 55011);
    puts("Temperatures for a manual gearbox passed");
}
