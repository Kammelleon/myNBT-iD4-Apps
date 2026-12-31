// SPDX-License-Identifier: GPL-3.0-only
// the learned tank: only high and steady levels count, it never shrinks and it outlives a restart
#include "apps/trip-cost/page/fullest.hpp"
#include <assert.h>

using cost::Fullest;

static void see(Fullest& tank, int level, int times) {
    while (times--) tank.see(level);
}

int main() {
    Fullest tank;
    tank.load("no-such-file");
    see(tank, 33, 20);
    see(tank, 44, 20);
    assert(!tank.litres() && !tank.due());
    see(tank, 56, 4);
    assert(!tank.litres());
    // one lower reading in the row is the level that all of them reach
    tank.see(55);
    assert(tank.litres() == 55 && tank.due());
    assert(tank.keep(".", "test-fullest", "test-fullest.tmp") && !tank.due());
    // a gap or a lower level starts the row again
    see(tank, 57, 4);
    tank.see(0);
    see(tank, 57, 4);
    tank.see(40);
    see(tank, 57, 4);
    assert(tank.litres() == 55);
    see(tank, 30, 50);
    assert(tank.litres() == 55 && !tank.due());

    Fullest next;
    next.load("test-fullest");
    assert(next.litres() == 55 && !next.due());
    see(next, 57, 5);
    assert(next.litres() == 57 && !next.keep(".", "no-such-folder/fullest", "no-such-folder/fullest.tmp"));
    assert(next.litres() == 57 && !next.due());
    next.load("test-fullest");
    assert(next.litres() == 57);

    const char* const bad[] = {"", "x\n", "44\n", "100\n", "55.5\n"};
    for (unsigned i = 0; i < sizeof bad / sizeof *bad; ++i) {
        FILE* out = fopen("test-fullest", "w");
        assert(out && fputs(bad[i], out) >= 0 && !fclose(out));
        Fullest none;
        none.load("test-fullest");
        assert(!none.litres());
    }
    remove("test-fullest");
    puts("Learned tank passed");
}
