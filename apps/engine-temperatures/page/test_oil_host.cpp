// SPDX-License-Identifier: GPL-3.0-only
// the oil temperature from the engine's own sensor beside iDrive's value
#include "apps/engine-temperatures/page/temperatures.hpp"
#include <assert.h>

const sport_page::Files sport_page::files = SPORT_PAGE_FILES(".", "lib.so", "want", "did", "loaded",
                                                              "temperatures.log", "reader.log", "TEST");
using namespace sport_page;

static const char petrol[] = "12 580F 1 0.75 1 -48 0\n18 DA12 2 1 1 -48 1\n12 4425 2 0.1 1 0 1\n-\n";
static const char diesel[] = "12 4843 2 0.01 1 -100 0 list\n18 DA12 2 1 1 -48 1\n12 4517 2 0.01 1 -100 0 list\n-\n";

struct View : Temperatures {
    unsigned ids[max_images];
    SportData idrive;

    explicit View(const char* text) {
        TempChannels table;
        assert(sport::parseChannels(text, table.scales, TempChannels::count));
        table.loaded = true;
        useChannels(table);
        const SportData data = {0, 0, 0, 96, 108, SPORT_COOLANT | SPORT_OIL};
        idrive = data;
    }

    // the three digits of the oil in the Basic style, or -1 for a dash
    int oil(uint64_t ms) {
        expire(ms);
        select(idrive, ids);
        int value = 0;
        for (unsigned i = 3; i--;) {
            const unsigned glyph = ids[6 + i] - 55001;
            assert(glyph <= 11);
            value = value * 10 + (glyph < 10 ? glyph : 0);
        }
        return ids[6] == 55011 ? -1 : value;
    }
};

// iDrive's value never shows before the sensor's, so the gauge does not jump on entry
static void sensor() {
    View v(petrol);
    assert(v.oil(1000) == -1 && v.wantedDids(1000) == 7);
    v.didReply(TempChannels::oil, 826, 1900);
    assert(v.oil(1900) == 83 && v.oil(7900) == 83 && v.wantedDids(1901) == 3);
    // a sensor that stops leaves a dash, and iDrive's value counts once it stays away
    assert(v.oil(7901) == -1 && v.oil(16899) == -1 && v.oil(16900) == 108);
    v.didReply(TempChannels::oil, 65500, 17000);
    assert(v.ids[1] == 55007 && v.oil(17000) != 108);
}

// an answer of zero, a refusal and a table without the sensor leave iDrive's value
static void none() {
    View silent(petrol), refused(petrol), without("12 580F 1 0.75 1 -48 0\n18 DA12 2 1 1 -48 1\n-\n-\n");
    assert(silent.oil(1000) == -1);
    silent.didReply(TempChannels::oil, 0, 1500);
    assert(silent.oil(1500) == -1 && silent.oil(4999) == -1 && silent.oil(5000) == 108);
    assert(refused.oil(1000) == -1);
    refused.didRefused(TempChannels::oil);
    assert(refused.oil(1100) == 108 && refused.wantedDids(1100) == 3);
    assert(without.oil(1000) == 108 && without.wantedDids(1000) == 3);
}

// a cold engine warms through zero without a gap
static void freezing() {
    View cold(petrol), diesels(diesel);
    cold.oil(1000), diesels.oil(1000);
    const unsigned petrols[] = {65530, 65534, 2, 7}, words[] = {9940, 9980, 10020, 10070};
    for (unsigned i = 0; i < 4; ++i) {
        const uint64_t ms = 1200 + 2100 * i;
        cold.didReply(TempChannels::oil, petrols[i], ms);
        diesels.didReply(TempChannels::oil, words[i], ms);
        assert(cold.oil(ms) == (i == 0 || i == 3) && diesels.oil(ms) == (i == 0 || i == 3));
        assert((cold.wantedDids(ms + 2001) & 4) && (diesels.wantedDids(ms + 2001) & 4));
    }
}

static void scales() {
    View v(diesel);
    v.oil(1000);
    v.didReply(TempChannels::oil, 14220, 1500);
    assert(v.oil(1500) == 42);
    // zero degrees for ever is a sensor that is not there, 65535 is no temperature
    for (unsigned raw = 10000; raw < 70000; raw += 55535) {
        v.didReply(TempChannels::oil, raw, 2000 + raw % 7);
        assert(v.oil(2010) == -1);
    }
}

// the page of an engine whose sensor says these degrees, with a warm coolant
static void with(View& v, unsigned raw) {
    v.expire(1000);
    v.didReply(TempChannels::oil, raw, 1500);
    v.oil(1500);
}

// oil of 65 degrees is ready in a diesel and still warming in a petrol engine
static void warm() {
    const int degrees[] = {64, 65, 78, 79};
    for (unsigned i = 0; i < 4; ++i) {
        View p(petrol), d(diesel);
        with(p, degrees[i] * 10);
        with(d, (degrees[i] + 100) * 100);
        const bool same = !memcmp(p.ids, d.ids, p.count() * sizeof(unsigned));
        assert(same == (degrees[i] < 65 || degrees[i] >= 79));
    }
}

int main() {
    warm();
    sensor();
    none();
    freezing();
    scales();
    puts("Temperatures oil sensor passed");
}
