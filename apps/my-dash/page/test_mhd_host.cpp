// SPDX-License-Identifier: GPL-3.0-only
// the map and cooling buttons, and what a rolling car or a stopped engine does to them
#include "apps/my-dash/page/test_press.hpp"

// the lit number is the last map the engine unit accepted, none at first
static void mapPresses() {
    sport_page::Dash page = ready(0);
    assert(at(M_MAPS) == MAPS);
    const char* const values[] = {"0", "1", "2", "3", "0"};
    for (unsigned i = 0; i < 5; ++i) {
        const uint64_t ms = 26000 + i * 10000;
        page.press(MAP_KEY, ms);
        show(page, idleData(), ms + 100);
        assert(at(M_MAPS) == MAPS + 5 + i % 4);
        Args args = page.task(ms + 1500);
        assert(runs(args, "map", values[i]));
        finish(page, args, "done", ms + 3000);
        assert(at(M_MAPS) == MAPS + 1 + i % 4);
    }
    // a refusal changes nothing, a missing answer leaves the map unknown
    page.press(MAP_KEY, 80000);
    finish(page, page.task(81500), "refused-22", 82000);
    show(page, idleData(), 90000);
    assert(at(M_MAPS) == MAPS + 1);
    page.press(MAP_KEY, 91000);
    finish(page, page.task(92500), "no-answer", 93000);
    assert(at(M_MAPS) == MAPS + 9);
    show(page, idleData(), 100000);
    assert(at(M_MAPS) == MAPS);
}

// the number is lit from what the engine unit says when the page opens, and the next press goes on from there
static void activeMap() {
    sport_page::Dash page = ready(0, "map-4");
    assert(at(M_MAPS) == MAPS + 4 && !page.task(60000));
    page.press(MAP_KEY, 61000);
    assert(runs(page.task(62500), "map", "0"));
    sport_page::Dash unclear = ready(0, "map-2");
    unclear.press(MAP_KEY, 26000);
    finish(unclear, unclear.task(27500), "unconfirmed", 28000);
    assert(!unclear.task(30000));
    Args args = unclear.task(31100);
    assert(runs(args, "look", "0"));
    finish(unclear, args, "map-2", 34100);
    assert(at(M_MAPS) == MAPS + 2);
    // a changed map is seen at the next visit, and a busy tunnel is tried once more
    unclear.enter();
    unclear.useChoices(Choices(true, true));
    args = unclear.task(40000);
    finish(unclear, args, "busy", 41000);
    assert(at(M_MAPS) == MAPS + 2 && !unclear.task(60900));
    args = unclear.task(61000);
    finish(unclear, args, "map-3", 62000);
    assert(at(M_MAPS) == MAPS + 3 && !unclear.task(200000));
    // no MultiMap: no numbers, and a press sends nothing
    sport_page::Dash single = ready(0, "no-multimap");
    assert(at(M_MAPS) == NO_DRIVE);
    single.press(MAP_KEY, 26000);
    show(single, idleData(), 26100);
    assert(at(M_MAPS) == MAPS + 9 && !single.task(60000));
}

// a rolling car takes a map back, before the program runs and while it does
static void mapFaults() {
    sport_page::Dash page = ready(0);
    page.press(MAP_KEY, 26000);
    page.moves(26500);
    show(page, idleData(), 26600);
    assert(at(M_MAPS) == MAPS + 10 && !page.task(60000));
    page.press(MAP_KEY, 61000);
    Args args = page.task(62500);
    assert(!page.cancelTask());
    page.moves(62600);
    assert(page.cancelTask());
    finish(page, args, "cancelled", 63000);
    assert(at(M_MAPS) == MAPS + 10 && !page.cancelTask());
    // the flap may move while driving
    page.press(FLAP_KEY, 70000);
    page.moves(70100);
    assert(runs(page.task(71500), "flap", "1") && !page.cancelTask());
}

static void coolingPresses() {
    sport_page::Dash page = ready(0);
    page.press(COOLING_KEY, 26000);
    Args args = page.task(27500);
    assert(runs(args, "cooling", "1"));
    finish(page, args, "done", 29000);
    assert(at(M_COOLING) == COOLING + 1);
    // back to normal also with the engine off, maximum only while it runs
    SportData off = idleData();
    off.rpm = 0;
    show(page, off, 30000);
    page.press(COOLING_KEY, 30100);
    args = page.task(31600);
    assert(runs(args, "cooling", "0"));
    finish(page, args, "done", 33000);
    assert(at(M_COOLING) == COOLING);
    show(page, off, 33100);
    page.press(COOLING_KEY, 34000);
    show(page, off, 34100);
    assert(at(M_COOLING) == COOLING + 5 && !page.task(60000));
}

// MHD+ without maximum cooling: the map and the flap stay
static void withoutCooling() {
    sport_page::Dash page = ready(0);
    page.useChoices(Choices(true, true));
    page.press(COOLING_KEY, 26000);
    show(page, idleData(), 26100);
    assert(at(M_COOLING) == NO_DRIVE && at(M_FLAP) != NO_FLAP && !page.task(60000));
}

int main() {
    withoutCooling();
    mapPresses();
    activeMap();
    mapFaults();
    coolingPresses();
    puts("My BMW maps and cooling passed");
}
