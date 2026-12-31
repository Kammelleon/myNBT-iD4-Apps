// SPDX-License-Identifier: GPL-3.0-only
// a control page with two tabs and the outcomes its program would leave
#ifndef PLATFORM_CONTROL_PAGE_TEST_PAGE_HOST_HPP
#define PLATFORM_CONTROL_PAGE_TEST_PAGE_HOST_HPP
#include "platform/control-page/control-page.hpp"
#include <assert.h>
#include <string>

using namespace control_page;
using engine_control::Command;

static const Command commands[] = {
    {"map", 0, 3, 3, {0x2F, 1, 0}, true, 0, 0},
    {"open", 0, 3, 3, {0x2F, 2, 1}, false, 0, "auto"},
    {"auto", 0, 3, 3, {0x2F, 2, 0}, false, 0, 0},
};
static const unsigned engines[] = {0x0F1910};
const engine_control::App engine_control::app = {"TEST", "lock", "outcome.test", commands, 3, engines, 1, 0, 0};
static const Button maps[] = {{"map", "Map 1", "Map taken.", -1, 0, 0}};
static const Button flap[] = {{"open", "Open", "Open.", 1, 0, 0}, {"auto", "Automatic", "Auto.", 0, 0, 0}};
static const Tab tabs[] = {{"Map", maps, 1}, {"Flap", flap, 2}};
enum { first_row, second_row, map_icon, flap_icon };
const Look control_page::look = {tabs, 2, 55000, "/program", "Hint", "Wrong engine", "Not in this tune", 0, 0, 0};
void control_page::report(const char*, const char*) {}

static unsigned picture, frame[2], focus;
static std::string shown(ControlPage& page) {
    SportData live = SportData();
    unsigned ids[3];
    assert(page.count() == 3);
    page.select(live, ids);
    picture = ids[0];
    frame[0] = ids[1] - 55003;
    frame[1] = ids[2] - 55003;
    focus = page.drawn();
    return page.text(0);
}

static const char* const* start(ControlPage& page, const char* command) {
    const char* const* args = page.task(0);
    assert(args && !strcmp(args[0], "/program") && !strcmp(args[1], command) && !args[4]);
    assert(!page.task(0) && shown(page) == "Sending...");
    return args;
}

static void leave(const char* id, const char* outcome) {
    FILE* file = fopen("outcome.test", "w");
    assert(file && fprintf(file, "%s %s\n", id, outcome) > 0 && !fclose(file));
}

static void visit(ControlPage& page) {
    assert(page.readings() == SPORT_KMH);
    unlink("outcome.test");
    page.enter();
    page.expire(1000);
    assert(shown(page) == "Checking the engine..." && page.wantedDids(1000));
    page.didReply(0, 0x0F1910, 1000);
    assert(shown(page) == "Hint" && !page.wantedDids(1000) && picture == 55000);
}

static void visitFlap(ControlPage& page) {
    visit(page);
    page.press(flap_icon, 1100);
    shown(page);
}
#endif
