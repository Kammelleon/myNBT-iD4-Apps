// SPDX-License-Identifier: GPL-3.0-only
// exercise guarded clears, repeated frames and the image budget on the dispatcher
#include <stdlib.h>
#include "apps/boost-sport/page/test_hmi_host.hpp"
#include "apps/boost-sport/page/page.cpp"
#include "apps/boost-sport/page/display.cpp"
#include "apps/boost-sport/page/subscriptions.cpp"
#include "apps/boost-sport/page/tick.cpp"

using namespace sport_page;

static void checkGuard() {
    assert(present(drawing));
}

static void blurOnClear() {
    checkGuard();
    bmw::setFocus(false);
    checkGuard();
}

static void guardedClears() {
    bmw::IDispatcher dispatcher;
    bmw::Bundle bundle;
    Page page(dispatcher, "test", bundle, bundle);
    bmw::setFocus(true);
    bmw::dispatch();
    assert(frames == 1 && visible && present(drawing));
    bmw::dispatch();
    assert(frames == 1 && counted == 1);
    bmw::setFocus(false);
    bmw::dispatch();
    assert(!clears && visible && !present(drawing));

    clearing = checkGuard;
    bmw::setFocus(true);
    bmw::dispatch();
    assert(clears == 1 && frames == 2 && visible && present(drawing));
    broken = true;
    rejected = 3;
    bmw::dispatch();
    assert(clears == 2 && present(drawing));
    bmw::dispatch();
    assert(clears == 3 && present(drawing));
    clearing = blurOnClear;
    bmw::dispatch();
    assert(clears == 4 && !visible && !present(drawing));
    page.close();
}

static unsigned budgetLogs() {
    FILE* log = fopen(RAM3_SPORT_PAGE_LOG, "r");
    assert(log);
    char line[256];
    unsigned matches = 0;
    while (fgets(line, sizeof line, log))
        if (strstr(line, "image budget of this iDrive session used up")) ++matches;
    fclose(log);
    return matches;
}

static void budgetStop() {
    bmw::IDispatcher dispatcher;
    bmw::Bundle bundle;
    Page page(dispatcher, "test", bundle, bundle);
    frames = clears = rejected = 0;
    broken = false;
    clearing = checkGuard;
    bmw::setFocus(true);
    bmw::dispatch();
    assert(visible && frames == 1 && present(drawing));
    image_calls = 39998;
    assert(publish(RAM3_SPORT_WANT, RAM3_SPORT_WANT ".tmp", "1", 1));
    ++checksum;
    bmw::dispatch();
    assert(image_calls == 40000 && frames == 2 && clears == 1 && !visible);
    assert(!present(RAM3_SPORT_INPUT) && !present(RAM3_SPORT_WANT) && !present(drawing));
    assert(!present(drawn) && !present(guard.disabled) && !bmw::queue.load());
    assert(budgetLogs() == 1);
    bmw::setFocus(true);
    assert(!bmw::queue.load());
    bmw::setFocus(false);
    bmw::setFocus(true);
    bmw::dispatch();
    assert(image_calls == 40000 && frames == 2 && clears == 1 && !present(drawing));
    assert(!present(RAM3_SPORT_INPUT) && !present(drawn) && budgetLogs() == 2);
    page.close();
}

static void budgetAfterBlur() {
    bmw::IDispatcher dispatcher;
    bmw::Bundle bundle;
    Page page(dispatcher, "test", bundle, bundle);
    image_calls = 39998;
    frames = clears = 0;
    clearing = 0;
    blur = true;
    bmw::setFocus(true);
    bmw::dispatch();
    assert(image_calls == 39999 && frames == 1 && !clears && visible && !present(drawing));
    blur = false;
    bmw::setFocus(true);
    bmw::dispatch();
    assert(image_calls == 40000 && frames == 1 && clears == 1 && !visible && !present(drawing));
    page.close();
}

int main() {
    char dir[] = "sport-display-XXXXXX";
    assert(mkdtemp(dir) && !chdir(dir));
    library("first");
    guardedClears();
    budgetStop();
    budgetAfterBlur();
    puts("PASS repeated frames, guarded entry and failure clears, and 40,000-call image budget");
}
