// SPDX-License-Identifier: GPL-3.0-only
// presses on On and Off, the confirmation, a car that moves and the outcome of the program
#include "apps/xdrive/page/test_car_host.hpp"

static void outcome(const char* id, const char* text) {
    FILE* file = fopen(RAM3_XDRIVE_OUTCOME, "w");
    assert(file && fprintf(file, "%s %s\n", id, text) > 0 && !fclose(file));
}

static void presses() {
    XDrive page;
    page.enter();
    page.expire(20000);
    identify(page, 20001);
    read(page, 21000, 1, 0x20);
    expect(page, 21000, Awd, "", On, Both);
    page.press(0, 21100);
    expect(page, 21110, Awd, "xDrive is already on.", On, Both);
    assert(!strcmp(page.text(2), "AWD"));
    page.press(1, 21200);
    expect(page, 21210, "Press Off again.", "", On, Both);
    assert(!strcmp(page.text(2), "Press again"));
    // one press that iDrive reports twice confirms nothing
    page.press(1, 21300);
    assert(!page.task(21300));
    read(page, 22000, 1, 0x20);
    page.press(1, 22500);
    expect(page, 22500, "Switching...", "Stay in P.", On, Both);
    const char* const* args = page.task(22500);
    assert(args && !strcmp(args[1], "off") && !strcmp(args[2], "27500") && !strcmp(args[3], "22500") && !args[4]);
    assert(!page.task(22600) && !page.cancelTask());
    // the car moved for a moment only
    page.moves(22650);
    expect(page, 22700, "Switching...", "Stay in P.", On, Both);
    assert(page.cancelTask());
    outcome("22500", "cancelled");
    page.taskEnded(23000, true);
    assert(!page.cancelTask());
    expect(page, 23000, "Checking...", "Cancelled.", Neither, Dark);
    // an outcome of another run says nothing about this one
    identify(page, 24600);
    read(page, 24700, 0, 0x28);
    expect(page, 24700, Rwd, "Cancelled.", Off, Rear);
    page.press(0, 24800);
    assert(page.task(24800) && page.wantedDids(24800));
    page.taskEnded(25000, true);
    expect(page, 25000, "Checking...", "The change is not confirmed.", Neither, Dark);
    expect(page, 41000, "No xDrive data.", "", Neither, Dark);
}

static void disarmed() {
    XDrive page;
    page.enter();
    page.expire(50000);
    identify(page, 50001);
    read(page, 51000, 1, 0x20);
    expect(page, 51000, Awd, "", On, Both);
    page.press(1, 51100);
    // the car rolls between two passes of the page
    page.moves(52190);
    page.press(1, 52200);
    assert(!page.task(52200));
    read(page, 52205, 1, 0x20);
    expect(page, 52210, Awd, "Stop the car first.", On, Both);
    live = SportData();
    expect(page, 60000, "No xDrive data.", "Stop the car first.", Neither, Dark);
    // a decision older than ten seconds is asked for again
    page.press(1, 60100);
    page.press(1, 70150);
    assert(!page.task(70150));
    page.press(1, 71200);
    assert(page.task(71200));
    page.taskEnded(72000, false);
    expect(page, 72000, "Checking...", "Diagnosis is busy. Try again.", Neither, Dark);
}

// On takes back an Off that is on its way, and a second Off changes nothing
static void secondThoughts() {
    XDrive page;
    page.enter();
    page.expire(80000);
    identify(page, 80001);
    read(page, 81000, 1, 0x20);
    expect(page, 81000, Awd, "", On, Both);
    page.press(1, 81100);
    page.press(1, 82200);
    assert(page.task(82200) && !page.cancelTask());
    page.press(1, 82300);
    assert(!page.cancelTask());
    page.press(0, 82400);
    assert(page.cancelTask() && !page.task(82400));
    page.taskEnded(82500, false);
    expect(page, 82500, "Checking...", "Cancelled.", Neither, Dark);
    assert(!strcmp(page.text(2), "Not now"));
    // Off does not stop the way back to all-wheel drive
    identify(page, 83000);
    read(page, 83100, 0, 0xE8);
    expect(page, 83100, Rwd, "Cancelled.", Off, Rear);
    page.press(0, 83200);
    page.press(1, 83300);
    assert(page.task(83300) && !page.cancelTask());
}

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
    expect(page, 97000, "Checking...", "", Neither, Dark);
}

int main() {
    presses();
    already();
    disarmed();
    secondThoughts();
    unlink(RAM3_XDRIVE_OUTCOME);
    puts("xDrive presses and outcomes passed");
}
