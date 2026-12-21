// SPDX-License-Identifier: GPL-3.0-only
// replay diagnostic data through the page: headline, function, axle light and front axle torque
#include "apps/xdrive/page/status.hpp"
#include "platform/sport-page/diagnostics.hpp"
#include <assert.h>

using namespace xdrive;
using sport_page::XDrive;

static unsigned changes;
void sport_page::reportXDrive(const xdrive::Readings&) { ++changes; }

static void identify(XDrive& page, unsigned egs = 0x0F14B0) {
    page.enter();
    page.expire(100);
    assert(page.wantedDids(100) == identities);
    page.didReply(Function, 1, 200);
    page.didReply(Dsc, 0x0F1BD0, 400);
    assert(page.wantedDids(400) == 6);
    page.didReply(Lmv, 0x0F1480, 700);
    page.didReply(Egs, egs, 1000);
}

enum { NoData = 55002, Awd, Rwd, Unsupported };
enum { Neither, On, Off };
enum { Dark = 55010, Rear, Both };

static void expect(XDrive& page, uint64_t ms, unsigned headline, unsigned function, unsigned light,
                   const char* number) {
    page.expire(ms);
    unsigned ids[11] = {};
    page.select(SportData(), ids);
    assert(page.count() == 10 && ids[0] == 55000 && !ids[10]);
    assert(ids[1] == headline && ids[4] == light);
    assert(ids[2] == (function == On ? 55007u : 55006u) && ids[3] == (function == Off ? 55009u : 55008u));
    const char* glyphs = "0123456789- ";
    assert(strlen(number) == 5);
    for (unsigned i = 0; i < 5; ++i) assert(ids[5+i] - 55013u < 12 && glyphs[ids[5+i]-55013] == number[i]);
}

static void independent() {
    XDrive page;
    identify(page);
    assert(page.wantedDids(1000) == 56);
    page.didReply(Function, 1, 1200);
    page.didReply(Target, 0x0D9B200Fu, 1500);
    page.didReply(Actual, 0x0D9E02, 1800);
    expect(page, 1800, Awd, On, Both, "  986");
    expect(page, 3001, Awd, Neither, Both, "  986");
    page.didReply(Function, 0, 3100);
    expect(page, 3301, Awd, Off, Both, "  986");
    page.didReply(Target, 0x09C4E80F, 3400);
    expect(page, 3601, NoData, Off, Dark, "  ---");
    page.didReply(Actual, 0x09C402, 3700);
    expect(page, 3800, Rwd, Off, Rear, "    0");
    page.didReply(Target, 0x09C4E00F, 3900);
    page.didReply(Actual, 0x09C40C, 4000);
    expect(page, 4000, NoData, Off, Dark, "  ---");
    page.didRefused(Target);
    assert(page.wantedDids(4000) == 40);
    page.didReply(Actual, 0x09C302, 4050);
    page.didReply(Actual, 0x09C402, 4010);
    expect(page, 4100, Rwd, Off, Rear, "   -1");
    page.didRefused(Actual);
    expect(page, 4200, NoData, Off, Dark, "  ---");
    assert(page.wantedDids(4200) == 8);
}

static void limits() {
    XDrive page;
    identify(page, 0x0F14B1);
    assert(!page.wantedDids(1500));
    expect(page, 15000, Unsupported, Neither, Dark, "  ---");
    identify(page);
    page.didReply(Function, 2, 1200);
    page.didReply(Target, 0x09C46001, 1300);
    page.didReply(Actual, 0x000001, 1400);
    expect(page, 1400, Awd, Neither, Both, "-2500");
    page.didReply(Actual, 0xFFFF02, 1500);
    expect(page, 1500, NoData, Neither, Dark, "  ---");
    page.didReply(Actual, 0x09C40A, 1600);
    expect(page, 1600, Rwd, Neither, Rear, "    0");
    page.didReply(Actual, 0x0109C402, 1700);
    assert(page.wantedDids(1700) == 24);
    expect(page, 1700, NoData, Neither, Dark, "  ---");
    page.enter();
    expect(page, 1800, NoData, Neither, Dark, "  ---");
    page.didReply(Dsc, 0x010F1BD0u, 1900);
    assert(!page.wantedDids(1900));
}

static void record() {
    assert(sport::channelCount == 6 && !sport::files.table);
    const unsigned ecu[] = {0x29, 0x19, 0x18, 0x29, 0x19, 0x19};
    const unsigned did[] = {0xF150, 0xF150, 0xF150, 0xDBE1, 0x4002, 0x4003};
    const unsigned width[] = {0, 0, 0, 1, 4, 3};
    for (unsigned i = 0; i < Count; ++i) {
        assert(sport::channel(i).ecu == ecu[i] && sport::channel(i).did == did[i]);
        assert(sport::channel(i).bytes == width[i]);
    }
    sport_page::DidRecord sample;
    assert(!sample.parse("S3 0 1 1 2 2 3 3 4 4 5 4294967296 6 6\n"));
    assert(!sample.parse("S3 0 1 1 2 2 3 3 4 4 5 5\n"));
    assert(sample.parse("S3 0 1 1 2 2 3 3 4 4 5 4294967295 6 6\n"));
    char line[180];
    snprintf(line, sizeof line, "S3 0 400 990160 700 988288 1000 988336 1300 0 1600 %u 1900 %u\n",
             0x09C4E80Fu, 0x09C402u);
    assert(sample.parse(line));
    XDrive page;
    page.enter();
    sport_page::DidVisit visit = sport_page::DidVisit();
    for (unsigned i = 0; i < 2; ++i) {
        visit.wanted = page.wantedDids(1900);
        visit.collect(page, sample, visit.wanted, 1900, 100);
    }
    changes = 0;
    expect(page, 1900, Rwd, Off, Rear, "    0");
    assert(changes == 1);
    unsigned ids[10];
    page.blank(ids);
    assert(ids[1] == NoData && ids[2] == 55006 && ids[3] == 55008 && ids[4] == Dark && ids[7] == 55023);
}

// torque alone logs at most every two seconds, a status change at once
static void torqueLog() {
    XDrive page;
    identify(page);
    unsigned ids[10];
    const unsigned torque[] = {0x09C502, 0x09C602, 0x09C702, 0x09C802};
    const uint64_t at[] = {1100, 1600, 3200, 3300};
    changes = 0;
    for (unsigned i = 0; i < 4; ++i) {
        page.didReply(Target, 0x09C4200F, at[i]);
        page.didReply(Actual, torque[i], at[i]);
        page.select(SportData(), ids);
    }
    assert(changes == 2);
    page.didReply(Target, 0x09C4E80F, 3400);
    page.select(SportData(), ids);
    assert(changes == 3);
}

int main() {
    independent();
    torqueLog();
    limits();
    record();
    puts("xDrive identity, independent signals, front axle torque and freshness passed");
    return 0;
}
