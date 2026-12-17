// SPDX-License-Identifier: GPL-3.0-only
// replay the xDrive page's five fields without an ECU or any vehicle connection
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

static void expect(XDrive& page, State expected, uint64_t ms) {
    page.expire(ms);
    unsigned ids[27] = {};
    page.select(SportData(), ids);
    assert(page.count() == 26 && ids[0] == 55000 && ids[1] == 55001u+expected && !ids[26]);
    for (unsigned i = 2; i < 26; ++i) assert(ids[i] >= 55010 && ids[i] <= 55026);
}

static void pairings() {
    XDrive page;
    const unsigned f[] = {1, 0, 0, 0, 1, 0, 1, 0, 1, 1, 2, 0};
    const unsigned q[] = {0x20, 0x28, 0x70, 0xE8, 0xE8, 0x20, 0xE0, 0x62, 0x60, 0x61, 0x20, 0xFF};
    const State states[] = {On, Off, Off, OffE8, Unknown, Unknown, Standby, Fallback, Fallback,
                            Fallback, Unknown, Unknown};
    for (unsigned i = 0; i < sizeof f / sizeof *f; ++i) {
        identify(page);
        assert(page.wantedDids(1000) == signals);
        expect(page, Checking, 1000);
        page.didReply(Target, 0x09C40001u | (q[i]<<8), 1250);
        expect(page, Checking, 1300);
        page.didReply(Function, f[i], 1500);
        expect(page, states[i], 1600);
        expect(page, Unavailable, 3500);
    }
}

static void loss() {
    XDrive page;
    identify(page, 0x0F14B1);
    assert(!page.wantedDids(1500));
    expect(page, Unsupported, 1500);
    expect(page, Unsupported, 15000);
    identify(page);
    page.didReply(Function, 0, 1200);
    page.didReply(Target, 0x09C4E801, 2200);
    expect(page, Unavailable, 2250);
    page.didReply(Function, 0, 2400);
    expect(page, OffE8, 2500);
    page.didReply(Function, 1, 2300);
    expect(page, OffE8, 2600);
    page.didReply(Target, 0x09C4E80F, 2700);
    expect(page, Unknown, 2710);
    page.didRefused(Target);
    assert(!page.wantedDids(2600));
    expect(page, Unavailable, 2750);
    page.enter();
    expect(page, Checking, 3000);
    expect(page, Unavailable, 13000);
    page.didReply(Dsc, 0x010F1BD0u, 13100);
    assert(!page.wantedDids(13100));
    expect(page, Unavailable, 13100);
}

static void record() {
    assert(sport::channelCount == 5 && !sport::files.table);
    const unsigned ecu[] = {0x29, 0x19, 0x18, 0x29, 0x19};
    const unsigned did[] = {0xF150, 0xF150, 0xF150, 0xDBE1, 0x4002};
    const unsigned width[] = {0, 0, 0, 1, 4};
    for (unsigned i = 0; i < Count; ++i) {
        assert(sport::channel(i).ecu == ecu[i] && sport::channel(i).did == did[i]);
        assert(sport::channel(i).bytes == width[i]);
    }
    sport_page::DidRecord sample;
    assert(!sample.parse("S3 0 1 1 2 2 3 3 4 4 5 4294967296\n"));
    assert(!sample.parse("S3 0 1 1 2 2 3 3 4 4\n"));
    assert(sample.parse("S3 0 1 1 2 2 3 3 4 4 5 4294967295\n"));
    char line[180];
    snprintf(line, sizeof line, "S3 0 400 990160 700 988288 1000 988336 1300 0 1600 %u\n", 0x09C4E801u);
    assert(sample.parse(line));
    XDrive page;
    page.enter();
    sport_page::DidVisit visit = sport_page::DidVisit();
    for (unsigned i = 0; i < 2; ++i) {
        visit.wanted = page.wantedDids(1600);
        visit.collect(page, sample, visit.wanted, 1600, 100);
    }
    changes = 0;
    expect(page, OffE8, 1600);
    unsigned ids[26];
    page.select(SportData(), ids);
    assert(ids[2] == 55010 && ids[3] == 55025 && ids[22] == 55024 && ids[23] == 55018);
    assert(changes == 1 && ids[24] == 55010 && ids[25] == 55011);
    page.blank(ids);
    for (unsigned i = 2; i < 26; ++i) assert(ids[i] == 55026);
}

int main() {
    pairings();
    loss();
    record();
    puts("xDrive identity, status, freshness and replay passed");
    return 0;
}
