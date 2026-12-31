// SPDX-License-Identifier: GPL-3.0-only
// one page with the values of an idling N55 and the images it chooses
#ifndef APPS_MY_DASH_PAGE_TEST_SCENE_HPP
#define APPS_MY_DASH_PAGE_TEST_SCENE_HPP
#include "apps/my-dash/page/screen.hpp"
#include <assert.h>
#include <stdlib.h>

const sport_page::Files sport_page::files =
    SPORT_PAGE_FILES(".", "x.so", "want", "did", "loaded", "page.log", "reader.log", "my-dash");

using namespace dash;
static unsigned ids[sport_page::max_images];

inline unsigned at(unsigned model) { return ids[model - FIRST_MODEL]; }

// with a name it writes the models and their images to that file
inline void show(sport_page::Dash& page, const SportData& data, uint64_t ms, const char* name = 0) {
    page.expire(ms);
    page.select(data, ids);
    FILE* f = name ? fopen(name, "w") : 0;
    for (unsigned i = 0; i < page.count(); ++i) {
        assert(ids[i] >= BACKDROP && ids[i] <= LAST_IMAGE);
        if (f) fprintf(f, "%u %u\n", FIRST_MODEL + i, ids[i]);
    }
    if (f) fclose(f);
}

// the digits of a number, its lowest cell first; dotted is the glyph set of the third cell
inline int number(unsigned model, unsigned base, unsigned dotted = 0) {
    int n = 0;
    bool negative = false;
    for (int i = 2; i >= 0; --i) {
        const unsigned glyph = at(model + i) - (dotted && i == 2 ? dotted : base);
        assert(glyph < 12);
        if (glyph == 10) negative = true;
        else if (glyph < 10) n = n * 10 + glyph;
    }
    return negative ? -n : n;
}

// boost with two decimals: the last digit and the image with the two before it
inline int boostNumber(unsigned model, unsigned base, unsigned lead) {
    return 10 * int(at(model + 1) - lead) + int(at(model) - base);
}

// the rail's two cells and the one with its thousands and hundreds
inline int railNumber(unsigned model, unsigned base, unsigned lead) {
    const int tens = at(model + 1) - base;
    return 100 * int(at(model + 2) - lead) + 10 * (tens < 10 ? tens : 0) + int(at(model) - base);
}

inline void useN55(sport_page::Dash& page) {
    static const char lines[] = "12 4205 2 0.078125 1 0 0\n12 4AB0 2 0.0390625 1 0 0\n12 58EF 2 0.0005 1 0 0\n"
        "12 4AC4 2 0.0005 1 0 0\n12 5889 2 0.00024414 1 0 0\n12 5816 2 0.00024414 1 0 0\n12 580F 1 0.75 1 -48 0\n"
        "12 4201 2 0.0390625 1 0 0\n12 4425 2 0.1 1 0 1\n18 DA12 2 1 1 -48 1\n12 586A 2 0.00025 1 6 0\n"
        "12 4A65 1 1 1 0 0\n19 400B 1 1 1 0 0 @10\n12 4310 2 0.01 1 0 1\n12 586F 2 1 1 0 1\n12 5862 2 1 1 0 0\n";
    FILE* f = fopen("channels", "w");
    fputs(lines, f);
    fclose(f);
    sport::ChannelScale scales[used];
    assert(sport::readChannels("channels", scales, used));
    page.useChannels(scales);
    page.useChoices(Choices(true, true));
}

// readings of a car at warm idle, in the order of dash::Channel
static const unsigned idle_raw[used] = {0x32BA, 0x6596, 0x4657, 0x468C, 0x0FCF, 0x1006, 0x6A, 0x6599,
                                        0x032A, 0x0077, 0x8C1C, 1, 0, 0x2A94, 0x09F5, 0x09F3};
static const double air_hpa = 0x6599 * 0.0390625;

inline void answerAll(sport_page::Dash& page, uint64_t ms) {
    for (unsigned i = 0; i < used; ++i) page.didReply(i, idle_raw[i], ms + i);
}

inline unsigned boostRaw(double mbar) { return unsigned((air_hpa + mbar) / 0.078125 + .5); }

inline SportData idleData() {
    SportData data = SportData();
    data.valid = SPORT_KMH | SPORT_RPM | SPORT_COOLANT | SPORT_OIL;
    data.rpm = 700;
    data.coolant = 95;
    data.oil = 96;
    return data;
}

inline void feedTank(sport_page::Dash& page, int litres, int range, int percent, int cabin10, uint64_t ms) {
    char text[120];
    snprintf(text, sizeof text, "{\"fuel\":{\"tanklevel\":%d,\"range\":%d,\"reserve\":0}}", litres, range);
    page.deliver(1, text, ms);
    snprintf(text, sizeof text, "{\"battery\":%d}", percent);
    page.deliver(2, text, ms);
    snprintf(text, sizeof text, "{\"temperatureInterior\":%s%d.%d}", cabin10 < 0 ? "-" : "", abs(cabin10) / 10,
             abs(cabin10) % 10);
    page.deliver(3, text, ms);
}

// a steady flow, one sample a second
inline void burn(sport_page::Dash& page, unsigned step, uint64_t from) {
    char text[60];
    for (unsigned i = 0; i < 6; ++i) {
        snprintf(text, sizeof text, "{\"consumption\":%u}", (65000 + i * step) & 0xFFFF);
        page.deliver(0, text, from + i * 1000);
    }
}
#endif
