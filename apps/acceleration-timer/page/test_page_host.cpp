// SPDX-License-Identifier: GPL-3.0-only
// the Acceleration page arms at a sampled standstill, times a run and asks for a quiet speed often
#include <stdlib.h>
#define SPORT_DME_FALLBACK 1
#include "platform/sport-page/test_hmi_host.hpp"
namespace page_runtime {
static uint64_t simulated_ms;
static uint64_t testTime() { return simulated_ms ? simulated_ms : now_ms(); }
}
#define now_ms testTime
#include "platform/sport-page/page.cpp"
#include "platform/sport-page/visit.cpp"
#include "platform/sport-page/subscriptions.cpp"
#include "platform/sport-page/tick.cpp"
#undef now_ms
#include "apps/acceleration-timer/page/runs.hpp"

TEST_SPORT_FILES("libAccelerationTimer.so", "ACCELERATION_TIMER");

using namespace sport_page;

static void advance(unsigned ms) {
    page_runtime::simulated_ms += ms;
}

static void timedRun() {
    library("first");
    assert(page_guard::mark(".", "displayed", "displayed.tmp"));
    page_runtime::simulated_ms = 1000;
    bmw::IDispatcher dispatcher;
    bmw::Bundle bundle;
    Runs screen;
    Page page(dispatcher, "test", bundle, bundle, screen);
    advance(3100);
    bmw::setFocus(true);
    bmw::dispatch();
    for (unsigned i = 0; i <= 5; ++i) {
        bmw::sample(0, true);
        advance(200);
    }
    bmw::dispatch();
    assert(bmw::models[202] == 55606 && bmw::calls == 2);
    bmw::sample(10, true);
    bmw::dispatch();
    assert(bmw::models[202] == 55607 && bmw::models[206] == 55613);
    advance(200);
    bmw::sample(20, true);
    bmw::dispatch();
    assert(bmw::models[206] == 55615 && bmw::models[212] == 55630);
    const unsigned calls = bmw::calls;
    advance(200);
    bmw::dispatch();
    assert(bmw::calls == calls);
    advance(451);
    bmw::dispatch();
    assert(bmw::models[202] == 55610 && bmw::models[206] == 55621);
    bmw::rejectModel = 202;
    bmw::rejected = 1;
    bmw::sample(40, true);
    bmw::dispatch();
    assert(bmw::models[209] == 55027 && bmw::models[212] == 55622);
    for (unsigned i = 0; i < 2; ++i) bmw::dispatch();
    bmw::rejectModel = 0;
    bmw::dispatch();
    assert(bmw::models[202] == 55605);
    page.close();
}

// a steady speed sends no change event, so the page asks after 300 ms instead of a second
static void quietSpeed() {
    library("second");
    bmw::subscriptions = 0;
    page_runtime::simulated_ms = 50000;
    bmw::IDispatcher dispatcher;
    bmw::Bundle bundle;
    Runs screen;
    Page page(dispatcher, "test", bundle, bundle, screen);
    advance(3100);
    bmw::setFocus(true);
    bmw::dispatch();
    bmw::sample(0, true);
    const unsigned asked = bmw::speedRequests;
    advance(350);
    bmw::dispatch();
    assert(bmw::speedRequests == asked + 1);
    page.close();
}

static void displayGuard() {
    unlink("displayed");
    library("trial");
    bmw::subscriptions = bmw::calls = readers = 0;
    bmw::IDispatcher dispatcher;
    bmw::Bundle bundle;
    Runs screen;
    Page page(dispatcher, "test", bundle, bundle, screen);
    advance(3100);
    bmw::setFocus(true);
    bmw::dispatch();
    advance(2300);
    bmw::dispatch();
    assert(!bmw::calls && present("active") && !present("displayed"));
    assert(bmw::subscriptions == 1 && readers == 1);
    FILE* file = fopen(RAM3_SPORT_WANT, "r");
    unsigned mask;
    assert(file && fscanf(file, "%*u 250 %u", &mask) == 1 && !fclose(file) && mask == 2);
    bmw::setFocus(false);
    assert(!present("active") && !present("displayed"));
    bmw::setFocus(true);
    bmw::dispatch();
    bmw::sample(100, true);
    bmw::dispatch();
    assert(!bmw::calls);
    advance(100);
    bmw::sample(8, true);
    bmw::dispatch();
    assert(bmw::calls && present("active"));
    advance(400);
    bmw::dispatch();
    assert(present("displayed") && !present("active"));
    page.close();
}

int main() {
    char dir[] = "timer-page-XXXXXX";
    assert(mkdtemp(dir) && !chdir(dir));
    bmw::expected = 1;
    timedRun();
    quietSpeed();
    displayGuard();
    puts("Acceleration page arming, run, abort and quiet speed passed");
}
