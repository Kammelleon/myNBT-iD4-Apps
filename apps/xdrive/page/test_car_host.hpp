// SPDX-License-Identifier: GPL-3.0-only
// readings replayed through the page and what it has to show; for the tests of the page
#ifndef APPS_XDRIVE_PAGE_TEST_CAR_HOST_HPP
#define APPS_XDRIVE_PAGE_TEST_CAR_HOST_HPP
#include "apps/xdrive/page/status.hpp"
#include <assert.h>
#include <stdlib.h>

using namespace xdrive;
using sport_page::XDrive;

void sport_page::reportXDrive(const xdrive::Readings&, const char*) {}
void sport_page::reportSwitch(const char*, const char*) {}
const char* const sport_page::switch_program = "nbt_xdrive";

enum { Neither, On, Off };
enum { Dark = 55000, Rear, Both };
enum { OnButton, OffButton, CancelButton, SwitchButton, OkButton };
static SportData live;

static void expect(XDrive& page, uint64_t ms, const char* headline, const char* below, int function, unsigned light) {
    page.expire(ms);
    unsigned ids[2] = {};
    page.select(live, ids);
    if (strcmp(page.text(0), headline) || strcmp(page.text(1), below)) {
        printf("%llu: %s | %s\n", static_cast<unsigned long long>(ms), page.text(0), page.text(1));
        abort();
    }
    assert(page.count() == 1 && ids[0] == light && !ids[1] && page.texts() == 6);
    assert(page.tick(0) == (function == On) && page.tick(1) == (function == Off));
}

static inline void identify(XDrive& page, uint64_t at, unsigned dsc = 0x0F1BD0) {
    assert(page.wantedDids(at) == identities);
    page.didReply(Function, 1, at + 1);
    page.didReply(Dsc, dsc, at + 2);
    page.didReply(Lmv, 0x0F1480, at + 3);
    page.didReply(Egs, 0x0F14B0, at + 4);
}

static void read(XDrive& page, uint64_t at, unsigned function, unsigned request) {
    page.didReply(Function, function, at);
    page.didReply(Target, 0x09C4000F | (request << 8), at);
}

static const char *const Awd = "All-wheel drive.", *const Rwd = "Rear-wheel drive.";
static const char *const Doubt = "Change not confirmed.";

static inline void outcome(const char* id, const char* text) {
    FILE* file = fopen(RAM3_XDRIVE_OUTCOME, "w");
    assert(file && fprintf(file, "%s %s\n", id, text) > 0 && !fclose(file));
}
#endif
