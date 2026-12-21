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

// the page's own readings settle a change the program could not confirm
static void unconfirmed() {
    XDrive page;
    page.enter();
    page.expire(140000);
    identify(page, 140001);
    read(page, 141000, 0, 0x28);
    expect(page, 141000, Rwd, "", Off, Rear);
    page.press(0, 141100);
    assert(page.task(141100));
    outcome("141100", "unconfirmed");
    page.taskEnded(142000, true);
    identify(page, 142100);
    read(page, 142500, 1, 0xE0);
    expect(page, 142500, "Start the engine.", "The change is not confirmed.", On, Dark);
    expect(page, 163000, "No xDrive data.", "The change is not confirmed.", Neither, Dark);
    // another press that leads to nothing does not take the doubt away
    read(page, 163100, 0, 0x28);
    expect(page, 163100, Rwd, "The change is not confirmed.", Off, Rear);
    page.press(1, 163200);
    expect(page, 163210, Rwd, "xDrive is already off.", Off, Rear);
    read(page, 163900, 0, 0x28);
    expect(page, 163900, Rwd, "xDrive is already off.", Off, Rear);
    expect(page, 178500, "No xDrive data.", "The change is not confirmed.", Neither, Dark);
    // nor does a second try that sends nothing
    page.press(0, 178600);
    assert(page.task(178600));
    outcome("178600", "blocked-not-in-park");
    page.taskEnded(178700, true);
    expect(page, 178700, "Checking...", "Select P first.", Neither, Dark);
    identify(page, 178710);
    expect(page, 194000, "No xDrive data.", "The change is not confirmed.", Neither, Dark);
    read(page, 195000, 1, 0x20);
    expect(page, 195000, Awd, "", On, Both);
}

// a press the page cannot act on yet, or at all, is answered in both layouts
static void tooEarly() {
    XDrive page;
    page.enter();
    page.expire(110000);
    page.press(0, 110100);
    expect(page, 110200, "Checking...", "Wait for the check to finish.", Neither, Dark);
    assert(!strcmp(page.text(2), "Not now") && !page.task(110200));
    identify(page, 110300);
    read(page, 110700, 1, 0x20);
    expect(page, 110700, Awd, "", On, Both);
    assert(!strcmp(page.text(2), "AWD"));
    // units that stay silent are no reason to wait longer
    page.enter();
    page.expire(112000);
    page.press(0, 118500);
    expect(page, 118500, "No xDrive data.", "A control unit did not answer.", Neither, Dark);
    page.enter();
    page.expire(115000);
    page.didRefused(Lmv);
    page.press(0, 115100);
    expect(page, 115200, "Checking...", "A control unit did not answer.", Neither, Dark);
    page.enter();
    page.expire(120000);
    identify(page, 120001, 0x0F2100);
    page.press(1, 120100);
    expect(page, 120200, "Not supported in this car.", "", Neither, Dark);
    assert(!strcmp(page.text(2), "Not now") && !page.task(120200));
    // one unit that does not fit rules the car out, whatever the others say
    page.enter();
    page.expire(125000);
    page.press(0, 125050);
    page.didRefused(Egs);
    page.didReply(Lmv, 0x0F2190, 125100);
    assert(!page.wantedDids(125100));
    expect(page, 125200, "Not supported in this car.", "", Neither, Dark);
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
    unconfirmed();
    tooEarly();
    unlink(RAM3_XDRIVE_OUTCOME);
    puts("xDrive hints passed");
}
