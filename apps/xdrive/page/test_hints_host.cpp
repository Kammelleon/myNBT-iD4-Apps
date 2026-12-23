// SPDX-License-Identifier: GPL-3.0-only
// the reasons the page gives when a press changes nothing, and a change nobody could confirm
#include "apps/xdrive/page/test_car_host.hpp"

static void refuses(XDrive& page, unsigned button, uint64_t at, const char* why) {
    page.press(button, at);
    assert(!page.task(at) && page.popup() == reason_popup);
    unsigned ids[2] = {};
    page.expire(at);
    page.select(live, ids);
    assert(!strcmp(page.text(4), "xDrive not changed") && !strcmp(page.text(5), why));
}

// the page's own readings settle a change the program could not confirm
static void unconfirmed() {
    XDrive page;
    page.enter();
    page.expire(140000);
    identify(page, 140001);
    read(page, 141000, 0, 0x28);
    expect(page, 141000, Rwd, "", Off, Rear);
    page.press(OnButton, 141100);
    assert(page.task(141100));
    // an outcome of another run says nothing about this one
    outcome("140000", "done");
    page.taskEnded(142000, true);
    expect(page, 142000, "Checking...", Doubt, Neither, Dark);
    assert(page.popup() == reason_popup && !strcmp(page.text(4), "xDrive") && !strcmp(page.text(5), Doubt));
    identify(page, 142100);
    read(page, 142500, 1, 0xE0);
    expect(page, 142500, "Start the engine.", Doubt, Neither, Dark);
    assert(!strcmp(page.text(2), "Not confirmed"));
    assert(page.popup() == reason_popup);
    expect(page, 163000, "No xDrive data.", Doubt, Neither, Dark);
    // a second try that sends nothing does not take the doubt away
    page.didReply(Function, 0, 163100);
    expect(page, 163100, "No xDrive data.", Doubt, Neither, Dark);
    page.press(OnButton, 163200);
    assert(page.task(163200));
    outcome("163200", "blocked-not-in-park");
    page.taskEnded(163300, true);
    expect(page, 163300, "Checking...", Doubt, Neither, Dark);
    assert(!strcmp(page.text(5), "Select P first."));
    identify(page, 163400);
    read(page, 164000, 1, 0x20);
    expect(page, 164000, Awd, "", On, Both);
    // why the second try sent nothing still stands; a doubt that is settled takes its own answer along
    assert(page.popup() == reason_popup && !strcmp(page.text(4), "xDrive not changed"));
    page.press(OkButton, 164050);
    page.press(OffButton, 164100);
    page.popupReady(ask_popup - 1, 164500);
    page.press(SwitchButton, 165100);
    assert(page.task(165100));
    outcome("165100", "unconfirmed");
    page.taskEnded(165500, true);
    assert(page.popup() == reason_popup);
    identify(page, 165600);
    read(page, 166000, 0, 0xE8);
    expect(page, 166000, Rwd, "", Off, Rear);
    assert(page.popup() == no_popup);
}

static void interrupted() {
    const char* const results[] = {"cancelled", "late", "done", "unknown", "refused-", NULL};
    for (const char* result : results) {
        XDrive page;
        page.enter();
        page.expire(1000);
        identify(page, 1001);
        read(page, 2000, 0, 0xE8);
        expect(page, 2000, Rwd, "", Off, Rear);
        page.press(OnButton, 2100);
        assert(page.task(2200) && page.popup() == wait_popup);
        if (result) outcome("2100", result);
        else unlink(RAM3_XDRIVE_OUTCOME);
        // the car can move after the result is written but before the task ends
        if (result && !strcmp(result, "done")) page.moves(4500);
        page.taskEnded(4600, true);
        expect(page, 4700, "Checking...", Doubt, Neither, Dark);
        assert(page.popup() == reason_popup && !strcmp(page.text(4), "xDrive") && !strcmp(page.text(5), Doubt));
        identify(page, 4800);
        read(page, 5800, 1, 0x20);
        expect(page, 5800, Awd, "", On, Both);
        assert(page.popup() == no_popup);
    }
}

// a press the page cannot act on yet, or at all
static void unsupported() {
    XDrive page;
    page.enter();
    page.expire(110000);
    refuses(page, OnButton, 110100, "Still checking the car.");
    expect(page, 125101, "No xDrive data.", "", Neither, Dark);
    assert(page.popup() == no_popup);
    // units that stay silent are no reason to wait longer
    refuses(page, OffButton, 125200, "No answer from the car.");
    page.enter();
    page.expire(130000);
    page.didRefused(Lmv);
    refuses(page, OnButton, 130100, "No answer from the car.");
    page.enter();
    page.expire(135000);
    identify(page, 135001, 0x0F2100);
    refuses(page, OffButton, 135100, "Not supported in this car.");
    // one unit that does not fit rules the car out, whatever the others say
    page.enter();
    page.expire(150000);
    page.didRefused(Egs);
    page.didReply(Lmv, 0x0F2190, 150100);
    assert(!page.wantedDids(150100));
    expect(page, 150200, "Not supported in this car.", "", Neither, Dark);
}

// each fits a line of a popup beside the split screen
static void lengths() {
    const char* const outcomes[] = {"busy", "no-link", "no-start", "no-answer", "unsupported",
        "blocked-moving", "blocked-speed-unknown", "blocked-not-in-park", "blocked-selector-unknown",
        "blocked-engine-off", "blocked-engine-fast", "blocked-engine-unknown", "blocked-not-ready",
        "blocked-ready-unknown", "blocked-function-unknown", "blocked-transfer-case-unknown",
        "blocked-transfer-case-busy", "blocked-transfer-case-protected", "blocked-manager", "blocked-disagree"};
    for (const char* outcome : outcomes) {
        const char* text = refusalReason(outcome);
        assert(text && strlen(text) <= 27 && strcmp(text, Doubt));
    }
    assert(!strcmp(refusalReason("refused-22"), "DSC refused the change.") && !refusalReason("none"));
}

static void refused() {
    XDrive page;
    page.enter();
    identify(page, 1000);
    read(page, 1500, 0, 0xE8);
    page.press(OnButton, 1600);
    assert(page.task(1700) && page.popup() == wait_popup);
    outcome("1600", "refused-22");
    page.taskEnded(2500, true);
    expect(page, 2600, "Checking...", "", Neither, Dark);
    assert(page.popup() == reason_popup && !strcmp(page.text(5), "DSC refused the change."));
}

int main() {
    refused();
    lengths();
    interrupted();
    unconfirmed();
    unsupported();
    unlink(RAM3_XDRIVE_OUTCOME);
    puts("xDrive reasons passed");
}
