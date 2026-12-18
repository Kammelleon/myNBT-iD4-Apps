// SPDX-License-Identifier: GPL-3.0-only
// host test of the parsing of the reader's record
#include "apps/fault-codes/page/faults.hpp"
#include <assert.h>
#include <stdio.h>
#include <string.h>

using namespace fault_page;

static void parsing() {
    Faults f;
    assert(!f.known() && f.count() == 0 && f.state(0) == unit_unlisted && !f.asked());
    assert(f.parse("U 12 A\nU 18 A\nU 29 N\n12 480D22 09\n18 931A04 20\n"));
    assert(f.known() && f.count() == 2 && f.asked());
    assert(f.state(0) == unit_answered && f.state(1) == unit_answered && f.state(2) == unit_silent);
    assert(f.at(0).ecu == 0x12 && f.at(0).code == 0x480D22 && f.at(0).state == 0x09);
    assert(f.at(1).ecu == 0x18 && f.at(1).code == 0x931A04);
    assert(f.count(0) == 1 && f.count(1) == 1 && f.count(2) == 0);
    assert(f.parse("") && f.known() && f.count() == 0 && !f.asked());
    assert(f.parse("U 12 N\n12 480D22 09"));
    assert(f.count() == 1 && f.state(0) == unit_silent && f.state(1) == unit_unlisted);
    // a unit with no name is accepted and does not show in the overview
    assert(f.parse("U 5A A\n5A 000001 01\n") && f.count() == 1 && !f.asked());
    assert(!f.parse("12 480D22\n") && f.count() == 1);
    assert(!f.parse("12 480D22 09 1\n") && !f.parse("12 -80D22 09\n") && !f.parse("123 480D22 09\n"));
    assert(!f.parse("12 1000000 09\n") && !f.parse("12 480D22 09\n\n") && f.count() == 1);
    assert(!f.parse("U 12\n") && !f.parse("U 12 X\n") && !f.parse("U 12 A 1\n") && !f.parse("U 100 A\n"));
    assert(!f.parse("U12 A\n") && !f.parse("U  12 A\n") && f.count() == 1);
}

static void listLimit() {
    Faults f;
    char text[64 * 14 + 14] = "";
    for (unsigned i = 0; i < 64; ++i) snprintf(text + i * 13, 14, "12 %06X 01\n", i);
    assert(f.parse(text) && f.count() == 64 && f.count(0) == 64);
    strcat(text, "12 000000 01\n");
    assert(!f.parse(text) && f.count() == 64);
}

int main() {
    parsing();
    listLimit();
    puts("fault record: ok");
    return 0;
}
