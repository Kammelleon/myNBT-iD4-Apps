// SPDX-License-Identifier: GPL-3.0-only
// a page with fresh values whose buttons are pressed, and the run of nbt_switch that follows
#ifndef APPS_MY_DASH_PAGE_TEST_PRESS_HPP
#define APPS_MY_DASH_PAGE_TEST_PRESS_HPP
#include "apps/my-dash/page/test_scene.hpp"

typedef const char* const* Args;
enum { FLAP_KEY = sport_page::Dash::flap_press, DRIVE_KEY = sport_page::Dash::drive_press,
       MAP_KEY = sport_page::Dash::map_press, COOLING_KEY = sport_page::Dash::cooling_press };

inline bool runs(Args args, const char* which, const char* value) {
    return args && !strcmp(args[0], DASH_HOME "/nbt_switch") && !strcmp(args[1], which) && !strcmp(args[2], value) &&
        !args[5];
}

inline void finish(sport_page::Dash& page, Args args, const char* outcome, uint64_t ms) {
    FILE* f = fopen(RAM3_DASH_OUTCOME, "w");
    fprintf(f, "%s %s\n", args[4], outcome);
    fclose(f);
    page.taskEnded(ms, true);
    show(page, idleData(), ms + 50);
}

// the look at the active map has ended with this
inline sport_page::Dash ready(unsigned mode, const char* look = "not-readable") {
    sport_page::Dash page;
    useN55(page);
    page.useChoices(Choices(true, true, false, false, true));
    show(page, idleData(), 20000);
    Args args = page.task(20010);
    assert(runs(args, "look", "0"));
    finish(page, args, look, 20100);
    answerAll(page, 25000);
    page.didReply(drive, mode, 25100);
    show(page, idleData(), 25200);
    return page;
}
#endif
