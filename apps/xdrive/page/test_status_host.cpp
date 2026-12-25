// SPDX-License-Identifier: GPL-3.0-only
// the drive, the ticks, the light and the texts for each state the car can report
#include "apps/xdrive/page/test_car_host.hpp"

static void states() {
    XDrive page;
    page.enter();
    expect(page, 100, "Checking...", "", Neither, Dark);
    identify(page, 200);
    assert(page.wantedDids(300) == signals);
    // no torque at the front wheels is still all-wheel drive
    read(page, 1000, 1, 0x20);
    expect(page, 1000, Awd, "", On, Both);
    assert(!strcmp(page.text(2), "AWD"));
    read(page, 2000, 0, 0xE8);
    expect(page, 2000, Rwd, "", Off, Rear);
    assert(!strcmp(page.text(2), "RWD"));
    // a value nobody knows is no refusal: the next one counts again
    read(page, 2050, 2, 0x20);
    expect(page, 2050, "State not confirmed.", "", Neither, Dark);
    assert(page.wantedDids(2050) == signals);
    page.didReply(Target, 0x09C4280F, 3500);
    expect(page, 3900, "Checking...", "", Neither, Dark);
    read(page, 4000, 1, 0xE0);
    expect(page, 4000, "Start the engine.", "", On, Dark);
    live.valid = SPORT_RPM;
    live.rpm = 700;
    read(page, 5000, 1, 0xE0);
    expect(page, 5000, "State not confirmed.", "", On, Dark);
    read(page, 6000, 0, 0x60);
    expect(page, 6000, "Transfer case fallback.", "", Off, Dark);
    live = SportData();
    expect(page, 9000, "Checking...", "", Neither, Dark);
    expect(page, 10100, "No xDrive data.", "", Neither, Dark);
    page.enter();
    page.expire(11000);
    identify(page, 11001, 0x0F2100);
    assert(!page.wantedDids(11010));
    expect(page, 11010, "Not supported in this car.", "", Neither, Dark);
    page.press(OffButton, 11020);
    assert(!page.task(11020));
}

// a missed reader cycle keeps the last On or Off on the screen; a longer silence still gives up
static void holds() {
    XDrive page;
    live = SportData();
    page.enter();
    page.expire(300000);
    identify(page, 300001);
    read(page, 301000, 0, 0xE8);
    expect(page, 301000, Rwd, "", Off, Rear);
    // the readings age out but the drive stays, even past the point a fresh visit would call it no data
    expect(page, 303000, Rwd, "", Off, Rear);
    assert(!strcmp(page.text(2), "RWD"));
    // one answer the transfer case missed: three seconds, five of quiet and the next round
    expect(page, 310000, Rwd, "", Off, Rear);
    // a fresh reading starts the hold again
    read(page, 310500, 0, 0xE8);
    expect(page, 310500, Rwd, "", Off, Rear);
    expect(page, 320000, Rwd, "", Off, Rear);
    // the whole hold window with nothing more degrades to no data
    expect(page, 321000, "No xDrive data.", "", Neither, Dark);
    // On holds the same way
    read(page, 324000, 1, 0x20);
    expect(page, 324000, Awd, "", On, Both);
    expect(page, 326000, Awd, "", On, Both);
    assert(!strcmp(page.text(2), "AWD"));
    // a reading that is neither plain On nor Off ends the hold at once
    read(page, 326500, 1, 0xE0);
    expect(page, 326500, "Start the engine.", "", On, Dark);
    expect(page, 328400, "No xDrive data.", "", Neither, Dark);
}

static void retryOn() {
    const char* const results[] = {"done", "already"};
    for (const char* result : results) {
        XDrive page;
        page.enter();
        identify(page, 1000);
        read(page, 1500, 1, 0x20);
        page.press(OffButton, 1600);
        page.popupReady(ask_popup - 1, 1700);
        page.press(SwitchButton, 2300);
        assert(page.task(2300));
        page.taskTimedOut(22300);
        expect(page, 22300, "Checking...", Doubt, Neither, Dark);
        assert(!strcmp(page.text(2), "Not confirmed"));
        page.press(OkButton, 22400);
        identify(page, 22500);
        page.press(OnButton, 22600);
        assert(page.task(22600));
        outcome("22600", result);
        page.taskEnded(23000, true);
        expect(page, 23000, "State not confirmed.", "", Neither, Dark);
        assert(!*page.text(2));
        identify(page, 23100);
        read(page, 23500, 1, 0x20);
        expect(page, 23500, Awd, "", On, Both);
        assert(page.popup() == no_popup && !strcmp(page.text(2), "AWD"));
        page.enter();
        expect(page, 24000, "Checking...", "", Neither, Dark);
    }
    unlink(RAM3_XDRIVE_OUTCOME);
}

static void leaveDuringHandover() {
    XDrive page;
    page.enter();
    identify(page, 1000);
    page.press(OnButton, 1100);
    assert(page.task(1100));
    page.enter();
    expect(page, 2000, "Checking...", "", Neither, Dark);
    assert(!*page.text(2) && page.popup() == no_popup);

    identify(page, 2100);
    page.press(OnButton, 2200);
    assert(page.task(2200));
    page.taskInterrupted();
    page.enter();
    expect(page, 3000, "Checking...", Doubt, Neither, Dark);
    assert(!strcmp(page.text(2), "Not confirmed"));
    identify(page, 3100);
    page.press(OnButton, 3200);
    assert(page.task(3200));
    page.popupClosed(wait_popup - 1);
    page.taskEnded(3300, false);
    expect(page, 3300, "Checking...", Doubt, Neither, Dark);
    assert(page.popup() == no_popup && !*page.text(5));
}

int main() {
    states();
    holds();
    retryOn();
    leaveDuringHandover();
    puts("xDrive states passed");
}
