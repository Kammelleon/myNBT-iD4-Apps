// SPDX-License-Identifier: GPL-3.0-only
// the flap and drive buttons, from the press to the record of nbt_switch
#include "apps/my-dash/page/test_press.hpp"

// two presses within 1.5 s are one command
static void drivePresses() {
    sport_page::Dash page = ready(0);
    page.press(DRIVE_KEY, 26000);
    show(page, idleData(), 26100);
    assert(at(M_DRIVE) == DRIVE + 6 && !page.task(27499));
    page.press(DRIVE_KEY, 27000);
    show(page, idleData(), 27100);
    assert(at(M_DRIVE) == DRIVE + 5 && !page.task(28400));
    Args args = page.task(28500);
    assert(runs(args, "drive", "1") && !page.task(28600));
    page.taskStarts(29000);
    assert(!strcmp(args[3], "37000") && !strcmp(args[4], "29000"));
    finish(page, args, "done", 31000);
    assert(at(M_DRIVE) == DRIVE + 2 && !page.task(60000));
}

static void driveFaults() {
    // three presses are back at the start
    sport_page::Dash around = ready(1);
    for (unsigned i = 0; i < 3; ++i) around.press(DRIVE_KEY, 26000 + i);
    assert(!around.task(60000));
    sport_page::Dash kept = ready(1);
    kept.press(DRIVE_KEY, 26000);
    Args args = kept.task(27500);
    assert(runs(args, "drive", "0"));
    finish(kept, args, "unconfirmed", 29000);
    assert(at(M_DRIVE) == DRIVE + 7);
    // the record of another run is no success
    sport_page::Dash old = ready(1);
    old.press(DRIVE_KEY, 26000);
    old.task(27500);
    old.taskStarts(28000);
    old.taskEnded(29000, true);
    show(old, idleData(), 29100);
    assert(at(M_DRIVE) == DRIVE + 7);
    sport_page::Dash stopped = ready(0);
    SportData off = idleData();
    off.rpm = 0;
    show(stopped, off, 25300);
    stopped.press(DRIVE_KEY, 25400);
    show(stopped, off, 25500);
    assert(at(M_DRIVE) == DRIVE + 8 && !stopped.task(60000));
    sport_page::Dash left = ready(0);
    left.press(DRIVE_KEY, 26000);
    left.enter();
    assert(!left.task(60000));
}

static void flapPresses() {
    sport_page::Dash page = ready(0);
    const char* const values[] = {"1", "2", "0"};
    const unsigned icons[] = {FLAP + 3, FLAP + 4, FLAP + 2};
    for (unsigned i = 0; i < 3; ++i) {
        const uint64_t ms = 26000 + i * 10000;
        page.press(FLAP_KEY, ms);
        Args args = page.task(ms + 1500);
        assert(runs(args, "flap", values[i]));
        finish(page, args, "done", ms + 3000);
        page.didReply(flap, 1, ms + 3100);
        show(page, idleData(), ms + 3200);
        assert(at(M_FLAP) == icons[i]);
    }
}

static void oneAfterTheOther() {
    sport_page::Dash page = ready(0);
    page.press(FLAP_KEY, 26000);
    page.press(DRIVE_KEY, 26000);
    Args args = page.task(27500);
    assert(runs(args, "flap", "1") && !page.task(27600));
    finish(page, args, "refused-31", 29000);
    assert(at(M_FLAP) == FLAP + 8 && runs(page.task(29100), "drive", "2"));
}

// a tool that was not chosen
static void nothingSent() {
    sport_page::Dash page = ready(0);
    page.useChoices(Choices());
    page.press(MAP_KEY, 26000);
    page.press(COOLING_KEY, 26000);
    page.press(FLAP_KEY, 26000);
    page.press(DRIVE_KEY, 26000);
    show(page, idleData(), 26100, "not_set_up");
    assert(at(M_FLAP) == NO_FLAP && at(M_DRIVE) == NO_DRIVE && !page.task(60000));
    assert(at(M_MAPS) == NO_DRIVE && at(M_COOLING) == NO_DRIVE);
}

// the page only sends what differs from its first images, which are those of the description: every symbol is there
static void unchosenSymbolsGo() {
    sport_page::Dash page;
    unsigned first[sport_page::max_images];
    page.blank(first);
    const unsigned from = page.first();
    assert(first[M_DRIVE - from] == DRIVE && first[M_FLAP - from] == FLAP);
    assert(first[M_MAPS - from] == MAPS && first[M_COOLING - from] == COOLING);
    page.enter();
    page.blank(first);
    assert(first[M_DRIVE - from] == NO_DRIVE && first[M_FLAP - from] == NO_FLAP);
    assert(first[M_MAPS - from] == NO_DRIVE && first[M_COOLING - from] == NO_DRIVE);
}

static void choicesFile() {
    FILE* f = fopen("tables", "w");
    fputs("{\"12\":\"MEVD172Y\",\"18\":\"\",\"flap_control\":\"mhd\",\"drive_control\":\"\"}\n", f);
    fclose(f);
    const Choices chosen = readChoices("tables"), none = readChoices("no such file");
    assert(chosen.mhd && !chosen.drive && !chosen.cooling && !none.mhd && !none.drive);
}

int main() {
    drivePresses();
    driveFaults();
    flapPresses();
    oneAfterTheOther();
    nothingSent();
    choicesFile();
    unchosenSymbolsGo();
    puts("My BMW buttons passed");
}
