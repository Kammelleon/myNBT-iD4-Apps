// SPDX-License-Identifier: GPL-3.0-only
// asking again when iDrive kept the menu
#include "platform/come-back/rule.hpp"
#include <assert.h>
#include <stdio.h>

using come_back::Rule;

enum { drive = 5, reverse = 2 };

// on the page, then reverse and out again at 15 s
static Rule reversed() {
    Rule r;
    r.focus(true, 1000);
    r.gear(reverse, 10000);
    r.focus(false, 10300);
    r.gear(drive, 15000);
    return r;
}

int main() {
    // one more try, then the page is left alone
    Rule twice = reversed();
    twice.visible(true, 15100);
    assert(twice.due(15800) && !twice.due(17700) && twice.due(17800));
    for (uint64_t now = 17900; now <= 30000; now += 100) assert(!twice.due(now));
    puts("Another request after parking passed");
}
