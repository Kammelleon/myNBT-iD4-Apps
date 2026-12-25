// SPDX-License-Identifier: GPL-3.0-only
// when the engine's own oil sensor replaces iDrive's value and when iDrive's value comes back
#include "platform/sport-page/oil_sensor.hpp"
#include <assert.h>

const sport_page::Files sport_page::files = SPORT_PAGE_FILES(".", "lib.so", "want", "did", "loaded",
                                                              "oil.log", "reader.log", "TEST");
using namespace sport_page;

static const char petrol[] = "12 4425 2 0.1 1 0 1\n";
static const char diesel[] = "12 4517 2 0.01 1 -100 0 list\n";
enum { dash = -1000, idrive = 108 };

struct Oil : OilSensor {
    explicit Oil(const char* text) {
        sport::ChannelScale scale;
        assert(sport::parseChannels(text, &scale, 1));
        enter(scale, true);
    }

    int shown(uint64_t ms) {
        expire(ms);
        const SportData data = {4500, 0, 0, 96, idrive, SPORT_RPM | SPORT_COOLANT | SPORT_OIL};
        const SportData out = measured(data);
        assert(out.rpm == 4500 && out.coolant == 96 && (out.valid & ~SPORT_OIL) == (SPORT_RPM | SPORT_COOLANT));
        return out.valid & SPORT_OIL ? out.oil : int(dash);
    }
};

static void answers() {
    Oil oil(petrol);
    assert(oil.shown(1000) == dash && oil.wanted(1000));
    oil.reply(826, 1900);
    assert(oil.shown(1900) == 83 && !oil.wanted(3900) && oil.wanted(3901));
    // a sensor that stops leaves a dash, and iDrive's value counts once it stays away
    assert(oil.shown(7900) == 83 && oil.shown(7901) == dash);
    assert(oil.shown(16899) == dash && oil.shown(16900) == idrive);
    oil.reply(65500, 17000);
    assert(oil.shown(17000) == -4);
}

static void silent() {
    Oil none(petrol), zero(petrol), refused(petrol), without("-\n");
    assert(none.shown(1000) == dash && none.shown(4999) == dash && none.shown(5000) == idrive);
    assert(zero.shown(1000) == dash);
    zero.reply(0, 1500);
    assert(zero.shown(1500) == dash && zero.shown(5000) == idrive);
    assert(!zero.wanted(9499) && zero.wanted(9500));
    assert(refused.shown(1000) == dash);
    refused.refuse();
    assert(refused.shown(1100) == idrive && !refused.wanted(1100));
    refused.reply(826, 1200);
    assert(refused.shown(1200) == idrive);
    assert(without.shown(1000) == idrive && !without.wanted(1000));
    OilSensor unread;
    unread.expire(1000);
    assert(!unread.decides() && !unread.wanted(1000));
}

static void scales() {
    Oil oil(diesel);
    assert(oil.shown(1000) == dash);
    oil.reply(19220, 1500);
    assert(oil.shown(1500) == 92);
    // zero degrees, a value past the scale and one wider than its channel are no temperature
    const unsigned wrong[] = {10000, 65535, 65536 + 19220};
    for (unsigned i = 0; i < 3; ++i) {
        oil.reply(19220, 2000 + 10 * i);
        oil.reply(wrong[i], 2005 + 10 * i);
        assert(oil.shown(2006 + 10 * i) == dash);
    }
}

int main() {
    answers();
    silent();
    scales();
    puts("Engine oil sensor passed");
}
