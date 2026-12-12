// SPDX-License-Identifier: GPL-3.0-only
// Exercise the real page logic without a vehicle, a QNX process or a graphics driver.
#include <stdlib.h>
#include "apps/boost-sport/page/test_hmi_host.hpp"
#include "apps/boost-sport/page/page.cpp"
#include "apps/boost-sport/page/subscriptions.cpp"
#include "apps/boost-sport/page/tick.cpp"

using namespace sport_page;

static void start() {
    unlink("disabled");
    unlink("active");
    assert(page_guard::mark(".", "armed", "armed.tmp"));
    broken = false;
    blur = false;
    clears = 0;
    visible = false;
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
    bmw::setFocus(true);
    broken = true;
    bmw::dispatch();
    assert(!visible && clears == 1 && access("disabled", F_OK) == 0);
    page.close();
}

static void blurWhilePresenting() {
    start();
    bmw::IDispatcher dispatcher;
    bmw::Bundle bundle;
    Page page(dispatcher, "test", bundle, bundle);
    bmw::setFocus(true);
    blur = true;
    bmw::dispatch();
    assert(!visible && clears == 1 && !bmw::queue.load());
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
    assert(!bmw::queue.load());
}

int main() {
    char dir[] = "sport-page-XXXXXX";
    assert(mkdtemp(dir) && !chdir(dir));
    quickReturn();
    blurWhilePresenting();
    closeDuringWait();
    puts("Sport page re-entry, blur during update and timer shutdown passed");
}
