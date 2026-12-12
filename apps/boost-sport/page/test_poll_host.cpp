// SPDX-License-Identifier: GPL-3.0-only
// Cross-check the CDS handover and the worker's permission record.
#include "apps/boost-sport/page/poll.hpp"
#include <assert.h>

using namespace sport_page;

static void delayedReplies() {
    Poll rpm;
    assert(rpm.begin(1000, 1, 300));
    rpm.refresh();
    assert(!rpm.begin(1100, 1, 300));
    assert(!rpm.begin(1200, 2, 300));
    assert(!rpm.finish(1200, 2));
    assert(rpm.begin(1201, 2, 300));
    assert(rpm.finish(1210, 2) == 1201);
    assert(!rpm.finish(1300, 2));
    assert(!rpm.begin(1400, 2, 300));
    assert(rpm.begin(1501, 2, 300));
    assert(!rpm.finish(3001, 2));
    assert(rpm.begin(3002, 2, 300));
}

static void partialRecovery() {
    Sample v[5] = {}, d[5] = {};
    Permission want = {1000, 9};
    v[rpm].stamp = 1030;
    v[rpm].value = 950;
    assert(want.narrow(v, 1040));
    char text[64];
    assert(want.format(text, sizeof text) == 11 && !strcmp(text, "1000 250 8\n"));
    mergeRecord("930 1100 0 0 0 0 900 95\n", d, 1040, 100);
    assert(liveValues(v, d, 1040).oil == 95 && liveValues(v, d, 1040).rpm == 950);
    mergeRecord("0 0 0 0 0 0 1045 96\n", d, 1050, 100);
    assert(liveValues(v, d, 1050).oil == 96);
    v[oil].stamp = 1055;
    v[oil].value = 97;
    assert(want.narrow(v, 1060) && !want.mask && liveValues(v, d, 1060).oil == 97);
}

int main() {
    delayedReplies();
    partialRecovery();
    puts("Sport asynchronous replies and partial CDS recovery passed");
}
