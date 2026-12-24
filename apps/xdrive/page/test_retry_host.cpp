// SPDX-License-Identifier: GPL-3.0-only
// control units that miss a question and are asked once more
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

int main() {
    asksAgain();
    unlink(RAM3_XDRIVE_OUTCOME);
    puts("xDrive second questions passed");
}
