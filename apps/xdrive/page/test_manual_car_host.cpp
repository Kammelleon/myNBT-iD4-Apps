// SPDX-License-Identifier: GPL-3.0-only
// a manual car: no gearbox to ask, and the parking brake holds it in place of P
#include "apps/xdrive/page/test_manual_car_host.hpp"

static void begin(XDrive& page, uint64_t at) {
    page.enter();
    page.expire(at);
    page.deliver(Info, Manual, at);
    assert(page.wantedDids(at) == manual_units);
    page.didReply(Dsc, 0x0F1BD0, at + 1);
    page.didReply(Lmv, 0x0F1480, at + 2);
    assert(page.wantedDids(at + 3) == signals);
    read(page, at + 1000, 1, 0x20);
    expect(page, at + 1000, Awd, "", On, Both);
}

static void refuses(XDrive& page, uint64_t at, const char* why) {
    page.press(OffButton, at);
    assert(page.popup() == reason_popup && !page.task(at));
    expect(page, at, Awd, "", On, Both);
    assert(!strcmp(page.text(5), why) && strlen(why) <= 27);
    page.press(OkButton, at);
}

static void switches() {
    XDrive page;
    meet(page, 1000);
    page.enter();
    begin(page, 6000);
    refuses(page, 7100, "No parking brake signal.");
    const unsigned released[] = {1, 4, 16}, unclear_values[] = {0, 3, 5, 12, 48}, set[] = {2, 8, 32};
    for (unsigned raw : released) {
        brake(page, raw, 7200);
        refuses(page, 7200, "Set the parking brake.");
    }
    for (unsigned raw : unclear_values) {
        brake(page, raw, 7250);
        refuses(page, 7250, "No parking brake signal.");
    }
    for (unsigned raw : set) {
        brake(page, raw, 7300);
        page.press(OffButton, 7300);
        assert(page.popup() == ask_popup);
        page.press(CancelButton, 7300);
    }
    confirm(page, 7400);
    const char* const* args = page.task(8000);
    assert(args && !strcmp(args[1], "off") && !strcmp(args[4], "manual") && !args[5] && !page.cancelTask());
    outcome("7900", "done");
    page.taskEnded(8500, true);
    // what kind of car it is outlives the change
    assert(page.wantedDids(8500) == manual_units);
    page.didReply(Dsc, 0x0F1BD0, 8600);
    page.didReply(Lmv, 0x0F1480, 8601);
    read(page, 8700, 0, 0xE8);
    expect(page, 8700, Rwd, "", Off, Rear);
    // the way back asks for the parking brake as well
    brake(page, 1, 8800);
    page.press(OnButton, 8800);
    assert(page.popup() == reason_popup && !page.task(8800));
    brake(page, 2, 8900);
    page.press(OnButton, 8900);
    args = page.task(8900);
    assert(args && !strcmp(args[1], "on") && !strcmp(args[4], "manual"));
}

// a brake that goes, or that nobody reports any more, takes the question and the running change along
static void letsGo() {
    XDrive page;
    meet(page, 5000);
    begin(page, 10000);
    brake(page, 2, 11100);
    page.press(OffButton, 11100);
    brake(page, 1, 11200);
    expect(page, 11200, Awd, "", On, Both);
    assert(page.popup() == reason_popup && !strcmp(page.text(5), "Set the parking brake."));
    page.press(OkButton, 11200);
    brake(page, 2, 11300);
    page.press(OffButton, 11300);
    page.expire(14300);
    assert(page.popup() == ask_popup);
    page.expire(14301);
    assert(page.popup() == reason_popup);
    // a report that came while the press waited for the page is newer than the press
    page.press(OkButton, 14301);
    brake(page, 2, 14400);
    page.press(OffButton, 14399);
    assert(page.popup() == ask_popup);
    const uint64_t starts[] = {20000, 40000};
    for (uint64_t at : starts) {
        begin(page, at);
        brake(page, 2, at + 1100);
        confirm(page, at + 1100);
        assert(page.task(at + 1700) && !page.cancelTask());
        if (at == starts[0]) brake(page, 1, at + 1800);
        else page.expire(at + 4101);
        assert(page.cancelTask());
        page.taskEnded(at + 4200, false);
        assert(page.popup() == no_popup);
    }
    begin(page, 60000);
    brake(page, 2, 61100);
    page.moves(61200);
    expect(page, 61200, Awd, "", On, Both);
    refuses(page, 61300, "Stop the car first.");
    // a new visit does not trust the last one's brake
    page.enter();
    begin(page, 62000);
    refuses(page, 63100, "No parking brake signal.");
}

int main() {
    switches();
    letsGo();
    unlink(RAM3_XDRIVE_OUTCOME);
    puts("xDrive in a manual car passed");
}
