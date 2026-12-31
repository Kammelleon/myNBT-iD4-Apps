// SPDX-License-Identifier: GPL-3.0-only
// a car whose gearbox never answers: its drive is shown, and a press on Off only reads
#include "apps/xdrive/page/test_car_host.hpp"

static void says(XDrive& page, uint64_t ms, const char* reason) {
    unsigned ids[2] = {};
    page.expire(ms);
    page.select(live, ids);
    assert(!page.task(ms) && page.popup() == reason_popup && !strcmp(page.text(5), reason));
}

// A car without an automatic gearbox shows its drive once the gearbox had its time. Off then only reads for the log.
static void others() {
    XDrive page;
    // another car is still ruled out, and a gearbox that answers in time is needed as before
    page.enter();
    page.expire(800000);
    page.didReply(Dsc, 0x0F2222, 800500);
    page.didReply(Lmv, 0x0F1480, 800800);
    expect(page, 811000, "Not supported in this car.", "", Neither, Dark);
    assert(page.wantedDids(811000) == 1u << Egs);
    // with a gearbox that answers Off asks its question as before
    page.enter();
    page.expire(900000);
    identify(page, 900001);
    read(page, 900500, 1, 0x20);
    page.press(OffButton, 900600);
    assert(!page.task(900600) && page.popup() == ask_popup);
}

int main() {
    XDrive page;
    page.enter();
    page.expire(700000);
    live.valid = SPORT_RPM;
    live.rpm = 760;
    page.didReply(Dsc, 0x0F1BD0, 700500);
    page.didReply(Lmv, 0x0F1480, 700800);
    expect(page, 700900, "Checking...", "", Neither, Dark);
    expect(page, 704800, "Checking...", "", Neither, Dark);
    assert(page.wantedDids(704800) == 1u << Egs);
    expect(page, 704900, "Checking...", "", Neither, Dark);
    assert(page.wantedDids(704900) == signals);
    read(page, 710500, 1, 0x20);
    expect(page, 710500, Awd, "", On, Both);
    page.press(OnButton, 710600);
    assert(!page.task(710600) && page.popup() == no_popup);
    page.press(OffButton, 711000);
    const char* const* args = page.task(711000);
    assert(args && !strcmp(args[1], "check") && page.popup() == wait_popup);
    unsigned ids[2] = {};
    page.select(live, ids);
    assert(!strcmp(page.text(3), "Reading the car..."));
    outcome("711000", "checked");
    page.taskEnded(716000, true);
    says(page, 716100, "Try again.");
    assert(!strcmp(page.text(1), "") && !strcmp(page.text(4), "xDrive not changed"));
    // a check that ended without a word is no change nobody could confirm
    page.press(OkButton, 717000);
    page.deliver(0, "{\"info\":{\"numberOfGears\":8,\"gearboxType\":2}}", 717050);
    page.didReply(Dsc, 0x0F1BD0, 717100);
    page.didReply(Lmv, 0x0F1480, 717200);
    page.expire(717300);
    page.expire(727000);
    page.press(OffButton, 727100);
    assert(page.task(727100));
    page.taskInterrupted();
    page.taskTimedOut(747200);
    says(page, 747300, "Needs an automatic gearbox.");
    assert(!strcmp(page.text(1), ""));
    others();
    live = SportData();
    unlink(RAM3_XDRIVE_OUTCOME);
    puts("xDrive without an automatic gearbox passed");
}
