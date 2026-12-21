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
    expect(page, 9000, "No xDrive data.", "", Neither, Dark);
    page.enter();
    page.expire(10000);
    identify(page, 10001, 0x0F2100);
    assert(!page.wantedDids(10010));
    expect(page, 10010, "Not supported in this car.", "", Neither, Dark);
    page.press(OffButton, 10020);
    assert(!page.task(10020));
}

int main() {
    states();
    puts("xDrive states passed");
}
