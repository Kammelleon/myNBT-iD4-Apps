// SPDX-License-Identifier: GPL-3.0-only
// the Performance page's oil from the engine's own sensor beside iDrive's value
#define SPORT_HOME "."
#include "apps/boost-sport/page/boost.hpp"
#include <assert.h>

const sport_page::Files sport_page::files = SPORT_PAGE_FILES(".", "lib.so", "want", "did", "loaded",
                                                              "performance.log", "reader.log", "TEST");
using namespace sport_page;

static const SportData idrive = {4500, 120, 520, 95, 105, SPORT_ALL};

// the page's images with this oil temperature
static void expected(int oil, unsigned* ids) {
    SportData data = idrive;
    data.oil = oil;
    if (oil < 0) data.valid &= ~SPORT_OIL;
    Boost plain;
    plain.select(data, ids);
}

static bool shows(Boost& page, uint64_t ms, int oil) {
    unsigned ids[max_images], wanted[max_images];
    page.expire(ms);
    page.select(idrive, ids);
    expected(oil, wanted);
    return !memcmp(ids, wanted, page.count() * sizeof(unsigned));
}

int main() {
    assert(sport::channelCount == 1 && sport::channels[0].ecu == 0x12 && sport::channels[0].did == 0x4425);
    Boost page;
    page.enter();
    // without the install's channels file nothing is asked and iDrive's value shows
    assert(!page.wantedDids(1000) && shows(page, 1000, 105));
    sport::ChannelScale scale;
    assert(sport::parseChannels("12 4517 2 0.01 1 -100 0 list\n", &scale, 1));
    page.useChannels(scale);
    assert(page.wantedDids(1000) == 1 && shows(page, 1000, -1));
    page.didReply(1, 19220, 1400);
    assert(shows(page, 1400, -1));
    page.didReply(0, 19220, 1500);
    assert(shows(page, 1500, 92) && !page.wantedDids(1500));
    page.didRefused(0);
    assert(shows(page, 1600, 105) && !page.wantedDids(9000));
    unsigned empty[max_images], blank[max_images];
    page.useChannels(scale);
    page.blank(blank);
    Boost().select(SportData(), empty);
    assert(!memcmp(blank, empty, page.count() * sizeof(unsigned)));
    puts("Performance oil sensor passed");
}
