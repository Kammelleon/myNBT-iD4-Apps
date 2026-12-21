// SPDX-License-Identifier: GPL-3.0-only
// what the page answers to a press that changes nothing, and how long that stands
#include "apps/xdrive/page/test_car_host.hpp"

// what the page last read counts only while it is fresh
static void already() {
    XDrive page;
    page.enter();
    page.expire(90000);
    identify(page, 90001);
    read(page, 91000, 1, 0x20);
    expect(page, 92700, Awd, "", On, Both);
    page.press(0, 92850);
    assert(page.task(92850));
    outcome("92850", "already");
    page.taskEnded(94000, true);
    expect(page, 94000, "Checking...", "xDrive is already on.", Neither, Dark);
    assert(!strcmp(page.text(2), ""));
    identify(page, 94100);
    read(page, 94500, 1, 0x20);
    expect(page, 94500, Awd, "xDrive is already on.", On, Both);
    assert(!strcmp(page.text(2), "AWD"));
    expect(page, 97000, "Checking...", "xDrive is already on.", Neither, Dark);
    expect(page, 100100, "No xDrive data.", "", Neither, Dark);
    // the first readings after a run can also say otherwise
    page.press(0, 100200);
    assert(page.task(100200));
    outcome("100200", "already");
    page.taskEnded(101000, true);
    identify(page, 101100);
    read(page, 101500, 0, 0xE8);
    expect(page, 101500, Rwd, "", Off, Rear);
}

// a press the page cannot act on yet, or at all, is answered in both layouts
static void tooEarly() {
    XDrive page;
    page.enter();
    page.expire(110000);
    page.press(0, 110100);
    expect(page, 110200, "Checking...", "Wait for the check to finish.", Neither, Dark);
    assert(!strcmp(page.text(2), "Not now") && !page.task(110200));
    page.enter();
    page.expire(120000);
    identify(page, 120001, 0x0F2100);
    page.press(1, 120100);
    expect(page, 120200, "Not supported in this car.", "", Neither, Dark);
    assert(!strcmp(page.text(2), "Not now") && !page.task(120200));
    // Off that was armed for a state the page has lost meanwhile asks again
    page.enter();
    page.expire(130000);
    identify(page, 130001);
    read(page, 131000, 1, 0x20);
    expect(page, 131100, Awd, "", On, Both);
    page.press(1, 131200);
    expect(page, 132700, "Press Off again.", "", On, Both);
    page.press(1, 132900);
    assert(!page.task(132900));
}

int main() {
    already();
    tooEarly();
    unlink(RAM3_XDRIVE_OUTCOME);
    puts("xDrive hints passed");
}
