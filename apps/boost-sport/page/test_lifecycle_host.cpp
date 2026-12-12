// SPDX-License-Identifier: GPL-3.0-only
// Exercise the real page logic without a vehicle, a QNX process or a graphics driver.
#include <stdlib.h>
#include "apps/boost-sport/page/test_hmi_host.hpp"
#include "apps/boost-sport/page/page.cpp"
#include "apps/boost-sport/page/display.cpp"
#include "apps/boost-sport/page/subscriptions.cpp"
#include "apps/boost-sport/page/tick.cpp"

using namespace sport_page;

static void start() {
    library("first");
    unlink("active");
    assert(page_guard::mark(".", "displayed", "displayed.tmp"));
    broken = false;
    blur = false;
    rejected = clears = panels = readers = gone = 0;
    visible = false;
}

static void leftClean() {
    assert(access("disabled", F_OK) != 0 && access("active", F_OK) != 0);
}

static void quickReturn() {
    start();
    bmw::IDispatcher dispatcher;
    bmw::Bundle bundle;
    Page page(dispatcher, "test", bundle, bundle);
    bmw::setFocus(true);
    bmw::dispatch();
    assert(visible);
    bmw::setFocus(false);
    assert(visible && !clears);
    bmw::setFocus(true);
    broken = true;
    bmw::dispatch();
    assert(!visible && clears == 1);
    page.close();
    leftClean();
}

static void blurWhilePresenting() {
    start();
    bmw::IDispatcher dispatcher;
    bmw::Bundle bundle;
    Page page(dispatcher, "test", bundle, bundle);
    bmw::setFocus(true);
    blur = true;
    bmw::dispatch();
    assert(visible && !clears && !bmw::queue.load());
    page.close();
    assert(visible && !clears);
}

static void transientRefusal(unsigned failures) {
    start();
    bmw::IDispatcher dispatcher;
    bmw::Bundle bundle;
    Page page(dispatcher, "test", bundle, bundle);
    bmw::setFocus(true);
    bmw::dispatch();
    rejected = failures;
    broken = true;
    for (unsigned i = 0; i < failures; ++i) {
        bmw::dispatch();
        assert(visible);
    }
    if (failures == 3) {
        usleep(190000);
        assert(!bmw::queue.load());
        bmw::setFocus(false);
        bmw::setFocus(true);
    }
    bmw::dispatch();
    assert(!visible && clears == failures + 1);
    page.close();
}

static void backwardStep() {
    start();
    bmw::IDispatcher dispatcher;
    bmw::Bundle bundle;
    Page page(dispatcher, "test", bundle, bundle);
    bmw::setFocus(true);
    bmw::dispatch();
    assert(visible);
    for (unsigned i = 0; i < 100 && !bmw::queue.load(); ++i) usleep(10000);
    bmw::Runnable* stranded = bmw::queue.exchange(0);
    assert(stranded);
    broken = true;
    bmw::dispatch();
    assert(!visible && clears == 1);
    stranded->run();
    assert(!visible && clears == 1);
    page.close();
}

static void closeDuringWait() {
    start();
    bmw::IDispatcher dispatcher;
    bmw::Bundle bundle;
    Page page(dispatcher, "test", bundle, bundle);
    bmw::setFocus(true);
    bmw::dispatch();
    bmw::dispatch();
    assert(visible);
    page.close();
    usleep(190000);
    assert(!bmw::queue.load() && !clears);
}

int main() {
    char dir[] = "sport-page-XXXXXX";
    assert(mkdtemp(dir) && !chdir(dir));
    quickReturn();
    blurWhilePresenting();
    closeDuringWait();
    transientRefusal(1);
    transientRefusal(3);
    backwardStep();
    puts("Sport page re-entry, blur during update and timer shutdown passed");
}
