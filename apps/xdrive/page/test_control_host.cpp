// SPDX-License-Identifier: GPL-3.0-only
// presses on On and Off, the question before Off, a car that moves and the outcome of the program
#include "apps/xdrive/page/test_car_host.hpp"

static void begin(XDrive& page, uint64_t at) {
    page.enter();
    page.expire(at);
    identify(page, at + 1);
    read(page, at + 1000, 1, 0x20);
    expect(page, at + 1000, Awd, "", On, Both);
    assert(page.popup() == no_popup);
}

static void off() {
    XDrive page;
    begin(page, 20000);
    // what is chosen already needs nothing
    page.press(OnButton, 21100);
    assert(page.popup() == no_popup && !page.task(21100));
    page.press(OffButton, 21200);
    assert(page.popup() == ask_popup && !page.task(21200));
    // a press before the knob stands on Cancel can meet its last place and answers nothing
    page.press(SwitchButton, 21900);
    page.popupReady(ask_popup - 1, 21950);
    // this one was pressed before that and only waited for the page
    page.press(SwitchButton, 21940);
    assert(page.popup() == ask_popup);
    page.press(SwitchButton, 22000);
    assert(page.popup() == ask_popup && !page.task(22000));
    page.press(SwitchButton, 22500);
    expect(page, 22500, "State not confirmed.", "", Neither, Dark);
    assert(page.popup() == wait_popup && !strcmp(page.text(3), "Switching xDrive off..."));
    const char* const* args = page.task(22500);
    assert(args && !strcmp(args[1], "off") && !strcmp(args[2], "27500") && !strcmp(args[3], "22500") && !args[4]);
    assert(!page.task(22600) && !page.cancelTask());
    outcome("22500", "done");
    page.taskEnded(23000, true);
    // the wait lasts until the page has read the car again, and no old state stands meanwhile
    expect(page, 23000, "State not confirmed.", "", Neither, Dark);
    identify(page, 23100);
    expect(page, 23200, "State not confirmed.", "", Neither, Dark);
    assert(page.popup() == wait_popup);
    read(page, 23500, 0, 0xE8);
    expect(page, 23500, Rwd, "", Off, Rear);
    assert(page.popup() == no_popup && !strcmp(page.text(2), "RWD"));
    // On asks nothing, and a car that no longer answers does not hold the wait open
    page.press(OnButton, 23600);
    assert(page.popup() == wait_popup && page.task(23600));
    expect(page, 23650, "State not confirmed.", "", Neither, Dark);
    assert(!strcmp(page.text(3), "Switching xDrive on..."));
    outcome("23600", "already");
    page.taskEnded(24000, true);
    expect(page, 33900, "State not confirmed.", "", Neither, Dark);
    assert(page.popup() == wait_popup);
    expect(page, 34000, "No xDrive data.", "", Neither, Dark);
    assert(page.popup() == no_popup);
}

// the question goes with a No, a Back, a car that rolls, two minutes and a state that is off by itself
static void unanswered() {
    XDrive page;
    begin(page, 50000);
    page.press(OffButton, 51100);
    page.press(CancelButton, 51200);
    assert(page.popup() == no_popup);
    page.press(OffButton, 51300);
    page.popupClosed(ask_popup - 1);
    assert(page.popup() == no_popup);
    page.press(SwitchButton, 51400);
    assert(!page.task(51400));
    page.press(OffButton, 51500);
    page.moves(51600);
    assert(page.popup() == no_popup);
    page.press(SwitchButton, 51700);
    assert(!page.task(51700));
    read(page, 51750, 1, 0x20);
    expect(page, 51800, Awd, "", On, Both);
    page.press(OffButton, 51900);
    assert(page.popup() == reason_popup && (page.expire(51900), true));
    expect(page, 51950, Awd, "", On, Both);
    assert(!strcmp(page.text(4), "xDrive not changed") && !strcmp(page.text(5), "Stop the car first."));
    page.press(OkButton, 52000);
    assert(page.popup() == no_popup);
    begin(page, 60000);
    page.press(OffButton, 61100);
    page.expire(181099);
    assert(page.popup() == ask_popup);
    page.press(SwitchButton, 181100);
    assert(page.popup() == no_popup && !page.task(181100));
    begin(page, 190000);
    page.press(OffButton, 191100);
    read(page, 191200, 0, 0xE8);
    expect(page, 191200, Rwd, "", Off, Rear);
    assert(page.popup() == no_popup);
}

static void cancelled() {
    XDrive page;
    begin(page, 200000);
    page.press(OffButton, 201100);
    page.popupReady(ask_popup - 1, 201500);
    page.press(SwitchButton, 202200);
    assert(page.task(202200) && !page.cancelTask());
    page.moves(202300);
    assert(page.cancelTask());
    outcome("202200", "cancelled");
    page.taskEnded(202500, true);
    assert(!page.cancelTask() && page.popup() == reason_popup);
    expect(page, 202500, "Checking...", Doubt, Neither, Dark);
    assert(!strcmp(page.text(5), Doubt));
    page.enter();
    expect(page, 210000, "Checking...", Doubt, Neither, Dark);
    assert(!strcmp(page.text(2), "Not confirmed"));
    identify(page, 210100);
    read(page, 211000, 1, 0x20);
    expect(page, 211000, Awd, "", On, Both);
    assert(!strcmp(page.text(2), "AWD"));
    page.press(OffButton, 211100);
    page.popupReady(ask_popup - 1, 211500);
    page.press(SwitchButton, 212200);
    assert(page.task(212200) && !page.cancelTask());
    page.popupClosed(wait_popup - 1);
    assert(page.popup() == no_popup && page.cancelTask());
    expect(page, 212250, "State not confirmed.", "", Neither, Dark);
    page.press(OffButton, 212300);
    page.press(OnButton, 212400);
    assert(page.cancelTask() && !page.task(212400));
    page.taskEnded(212500, false);
    expect(page, 212500, "Checking...", "", Neither, Dark);
    assert(page.popup() == no_popup && !page.cancelTask() && !*page.text(2) && !*page.text(5));
    identify(page, 212600);
    read(page, 213000, 1, 0x20);
    expect(page, 213000, Awd, "", On, Both);
    assert(!strcmp(page.text(2), "AWD"));
    // Menu right after the answer finds the question still open
    begin(page, 230000);
    page.press(OffButton, 231100);
    page.popupReady(ask_popup - 1, 231500);
    page.press(SwitchButton, 232200);
    page.popupClosed(ask_popup - 1);
    assert(page.popup() == no_popup && page.cancelTask());
}

int main() {
    off();
    unanswered();
    cancelled();
    unlink(RAM3_XDRIVE_OUTCOME);
    puts("xDrive presses and outcomes passed");
}
