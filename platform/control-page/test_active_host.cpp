// SPDX-License-Identifier: GPL-3.0-only
// a tab whose active setting the program can read: its mark, its words and what a change makes of them
#include "platform/control-page/control-page.hpp"
#include <assert.h>
#include <string>

using namespace control_page;
static const engine_control::Command commands[] = {
    {"open", 0, 3, 3, {0x2F, 2, 1}, false, 0, 0},
    {"map-1", 0, 3, 3, {0x2F, 1, 0}, true, 0, 0},
    {"map-2", 0, 3, 3, {0x2F, 1, 1}, true, 0, 0},
};
static const unsigned engines[] = {0x0F1910, 0x0F13F0};
static const engine_control::Active readable = {0x0F1910, 1, "TUNE", 2, 3, 1, 2};
const engine_control::App engine_control::app = {"TEST", "lock", "active.test", commands, 3, engines, 2, 0, &readable};
static const Button maps[] = {{"map-1", "Map 1", "Map 1 taken.", -1, "Map 1 - active", "Map 1 is active."},
                              {"map-2", "Map 2", "Map 2 taken.", -1, "Map 2 - active", "Map 2 is active."}};
static const Button flap[] = {{"open", "Open", "Open.", 1, 0, 0}};
static const Tab tabs[] = {{"Map", maps, 2}, {"Flap", flap, 1}};
const Look control_page::look = {tabs, 2, 55000, "/program", "Hint", "Wrong", "Not here", "Reading", "One map", "Kept"};
void control_page::report(const char*, const char*) {}

// the status and the two labels
static std::string shown(ControlPage& page) {
    unsigned ids[3];
    page.select(SportData(), ids);
    page.drawn();
    return std::string(page.text(0)) + "|" + page.text(2) + "|" + page.text(3);
}

static void finish(ControlPage& page, const char* command, const char* outcome) {
    const char* const* args = page.task(0);
    assert(args && !strcmp(args[1], command));
    FILE* file = fopen("active.test", "w");
    assert(file && fprintf(file, "%s %s\n", args[3], outcome) > 0 && !fclose(file));
    shown(page);
    page.taskEnded(0, true);
}

static void visit(ControlPage& page, const char* outcome) {
    page.enter();
    page.expire(1000);
    page.didReply(0, 0x0F1910, 1000);
    assert(shown(page) == "Reading|Map 1|Map 2" && !page.wantedDids(1000));
    // nothing else is sent meanwhile
    page.press(1, 1100);
    finish(page, "look", outcome);
}

int main() {
    static ControlPage page;
    visit(page, "is-1");
    assert(shown(page) == "Map 2 is active.|Map 1|Map 2 - active" && !page.task(0));
    page.press(0, 2000);
    finish(page, "map-1", "is-0");
    assert(shown(page) == "Map 1 is active.|Map 1 - active|Map 2");
    page.press(1, 3000);
    finish(page, "map-2", "is-0");
    assert(shown(page) == "Kept|Map 1 - active|Map 2");
    // refused before it was sent: the map is still known, but not after an answer that says less
    page.press(1, 4000);
    finish(page, "map-2", "blocked-moving");
    assert(shown(page) == "Not sent: stop the car first.|Map 1 - active|Map 2");
    page.press(1, 5000);
    finish(page, "map-2", "done");
    assert(shown(page) == "Map 2 taken.|Map 1|Map 2");
    // one map only: a press sends nothing
    visit(page, "is-none");
    page.press(1, 6000);
    assert(!page.task(0) && shown(page) == "One map|Map 1|Map 2");
    page.press(3, 6100);
    shown(page);
    assert(shown(page) == "Hint|Open|");
    page.press(0, 6200);
    finish(page, "open", "done");
    assert(shown(page) == "Open.|Open|");
    visit(page, "not-readable");
    assert(shown(page) == "Hint|Map 1|Map 2");
    // an engine whose memory nobody has recorded is not asked
    page.enter();
    page.expire(1000);
    page.didReply(0, 0x0F13F0, 1000);
    assert(!page.task(0) && shown(page) == "Hint|Map 1|Map 2");
    unlink("active.test");
}
