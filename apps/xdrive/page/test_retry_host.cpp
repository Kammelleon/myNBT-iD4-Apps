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

int main() {
    asksAgain();
    silentTransferCase();
    unlink(RAM3_XDRIVE_OUTCOME);
    puts("xDrive second questions passed");
}
