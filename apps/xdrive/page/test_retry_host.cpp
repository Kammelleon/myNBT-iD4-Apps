// SPDX-License-Identifier: GPL-3.0-only
// control units that miss a question: what is asked again and what a silent transfer case still allows
#include "apps/xdrive/page/test_car_host.hpp"

static void says(XDrive& page, uint64_t ms, const char* reason) {
    unsigned ids[2] = {};
    page.expire(ms);
    page.select(live, ids);
    assert(!page.task(ms) && page.popup() == reason_popup && !strcmp(page.text(5), reason));
}

static void ask(XDrive& page, uint64_t at) {
    page.enter();
    page.expire(at);
    identify(page, at + 1);
    read(page, at + 1000, 1, 0x20);
    page.press(OffButton, at + 1100);
    page.popupReady(ask_popup - 1, at + 1500);
    page.press(SwitchButton, at + 2200);
    assert(page.popup() == wait_popup && page.task(at + 2200));
}

// a program that got no answer has sent nothing, so it runs once more under the same wait and then gives up
static void asksAgain() {
    XDrive page;
    ask(page, 240000);
    outcome("242200", "no-answer");
    page.taskEnded(250000, true);
    expect(page, 250050, "State not confirmed.", "", Neither, Dark);
    assert(page.popup() == wait_popup);
    const char* const* args = page.task(250100);
    assert(args && !strcmp(args[1], "off") && !strcmp(args[2], "255000") && !strcmp(args[3], "250000"));
    outcome("250000", "no-answer");
    page.taskEnded(258000, true);
    says(page, 258100, "No answer from the car.");
    // any other outcome ends it at once, also one of the second run
    ask(page, 270000);
    outcome("272200", "no-answer");
    page.taskEnded(280000, true);
    assert(page.task(280050));
    page.moves(280100);
    assert(page.cancelTask());
    page.taskEnded(280200, false);
    assert(!page.task(280300) && page.popup() == no_popup);
}

// a silent transfer case holds Off back but not the way back to all-wheel drive
static void silentTransferCase() {
    XDrive page;
    page.enter();
    page.expire(300000);
    page.didReply(Dsc, 0x0F1BD0, 300500);
    page.press(OnButton, 301000);
    says(page, 301100, "Still checking the car.");
    page.press(OkButton, 301500);
    page.press(OffButton, 311000);
    says(page, 311100, "No answer from the car.");
    page.press(OkButton, 311500);
    page.press(OnButton, 312000);
    const char* const* args = page.task(312000);
    assert(args && !strcmp(args[1], "on") && !strcmp(args[2], "317000"));
    // the reader still holds the tunnel for its silent question; the time to send starts after it
    page.taskStarts(318500);
    assert(!strcmp(args[2], "323500") && !strcmp(args[3], "312000"));
    page.enter();
    page.expire(320000);
    page.didReply(Dsc, 0x0F2100, 320500);
    page.press(OnButton, 331000);
    says(page, 331100, "Not supported in this car.");
}

// the transfer case sleeps until the engine runs, so the page asks for the engine and has the car a moment later
static void sleepingTransferCase() {
    XDrive page;
    live.valid = SPORT_RPM | SPORT_KMH;
    live.rpm = 0;
    page.enter();
    page.expire(400000);
    page.didReply(Dsc, 0x0F1BD0, 400500);
    page.didReply(Egs, 0x0F14B8, 409000);
    expect(page, 411000, "Start the engine.", "", Neither, Dark);
    page.press(OffButton, 411000);
    says(page, 411000, "Start the engine first.");
    page.press(OkButton, 412000);
    live.rpm = 760;
    expect(page, 430000, "No xDrive data.", "", Neither, Dark);
    page.press(OffButton, 430000);
    says(page, 430000, "No answer: transfer case.");
    page.press(OkButton, 431000);
    assert(page.wantedDids(431000) == 1u << Lmv);
    page.didReply(Lmv, 0x0F1480, 432000);
    read(page, 432700, 1, 0x20);
    expect(page, 432700, Awd, "", On, Both);
    page.press(OffButton, 433000);
    assert(page.popup() == ask_popup);
    // a plug-in hybrid drives with its engine off, and a car without an automatic gearbox names that
    page.enter();
    page.expire(500000);
    live.rpm = 0;
    page.didReply(Dsc, 0x0F1BD0, 500500);
    page.didReply(Egs, 0x0F1F20, 509000);
    expect(page, 511000, "No xDrive data.", "", Neither, Dark);
    page.enter();
    page.expire(600000);
    live.rpm = 760;
    page.didReply(Dsc, 0x0F1BD0, 600500);
    page.didReply(Lmv, 0x0F1480, 600800);
    page.press(OnButton, 605000);
    says(page, 605000, "Still checking the car.");
    page.press(OkButton, 606000);
    page.press(OffButton, 611000);
    says(page, 611000, "No answer: gearbox.");
    live = SportData();
}

int main() {
    asksAgain();
    silentTransferCase();
    sleepingTransferCase();
    unlink(RAM3_XDRIVE_OUTCOME);
    puts("xDrive second questions passed");
}
