// SPDX-License-Identifier: GPL-3.0-only
// A fault or a painter that left ends at most the visit, and nothing is written to flash.
#include <stdlib.h>
#include "apps/boost-sport/page/test_hmi_host.hpp"
namespace page_runtime {
static uint64_t simulated_ms;
static uint64_t testTime() { return simulated_ms ? simulated_ms : now_ms(); }
}
#define now_ms testTime
#include "apps/boost-sport/page/page.cpp"
#include "apps/boost-sport/page/display.cpp"
#include "apps/boost-sport/page/subscriptions.cpp"
#include "apps/boost-sport/page/tick.cpp"

#undef now_ms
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

// After three faults the page stays off until the next start.
static void faultsAreBounded() {
    start();
    bmw::IDispatcher dispatcher;
    bmw::Bundle bundle;
    Page page(dispatcher, "test", bundle, bundle);
    for (unsigned visit = 0; visit < 3; ++visit) {
        broken = visit != 1;
        bmw::setFocus(true);
        bmw::dispatch();
        assert(visible == (visit == 1));
        bmw::setFocus(false);
        assert(visible == (visit == 1));
    }
    broken = true;
    bmw::setFocus(true);
    bmw::dispatch();
    bmw::setFocus(false);
    broken = false;
    bmw::setFocus(true);
    bmw::dispatch();
    assert(!visible && !bmw::queue.load());
    page.close();
    leftClean();
}

// The painter may leave between the page's check and its next frame.
static void painterLeft() {
    start();
    bmw::IDispatcher dispatcher;
    bmw::Bundle bundle;
    Page page(dispatcher, "test", bundle, bundle);
    bmw::setFocus(true);
    bmw::dispatch();
    bmw::dispatch();
    assert(visible && panels == 1 && counted == 1);
    // a new painter counts from one again, so its first frame must not look like the last one shown
    gone = 1;
    bmw::dispatch();
    assert(visible && panels == 2 && counted == 0);
    gone = 2;
    bmw::dispatch();
    assert(!visible && panels == 2);
    page.close();
    leftClean();
}

// No new painter is started over a frame of the old one that cannot be removed.
static void frameStuck() {
    start();
    bmw::IDispatcher dispatcher;
    bmw::Bundle bundle;
    Page page(dispatcher, "test", bundle, bundle);
    bmw::setFocus(true);
    bmw::dispatch();
    bmw::dispatch();
    assert(visible && panels == 1);
    assert(!mkdir(RAM3_SPORT_FRAME, 0755));
    gone = 1;
    bmw::dispatch();
    assert(!visible && panels == 1 && !rmdir(RAM3_SPORT_FRAME));
    page.close();
    leftClean();
}

static void advance(unsigned ms) {
    for (; ms > 2000; ms -= 2000) {
        page_runtime::simulated_ms += 2000;
        bmw::dispatch();
    }
    page_runtime::simulated_ms += ms;
}

static void allRefused() {
    start();
    page_runtime::simulated_ms = 1000;
    bmw::IDispatcher dispatcher;
    bmw::Bundle bundle;
    Page page(dispatcher, "test", bundle, bundle);
    bmw::setFocus(true);
    bmw::dispatch();
    advance(3000);
    bmw::dispatch();
    advance(2200);
    for (unsigned i = 0; i < 4; ++i) {
        bmw::dispatch();
        assert(readers == i + 1);
        FILE* file = fopen(RAM3_SPORT_WANT, "r");
        unsigned mask;
        assert(file && fscanf(file, "%*u 250 %u", &mask) == 1 && !fclose(file));
        assert(mask == 16 - (1u << i));
        char line[64];
        int n = snprintf(line, sizeof line, "S2 refused %u %u\n", unsigned(page_runtime::simulated_ms), 1u << i);
        assert(publish(RAM3_SPORT_DID, "reply.tmp", line, n));
        advance(6499);
        bmw::dispatch();
        assert(readers == i + 1);
        ++page_runtime::simulated_ms;
    }
    bmw::dispatch();
    assert(readers == 4 && !present(RAM3_SPORT_WANT));
    bmw::setFocus(false);
    bmw::setFocus(true);
    bmw::dispatch();
    advance(2200);
    bmw::dispatch();
    assert(readers == 5 && present(RAM3_SPORT_WANT));
    page.close();
}

int main() {
    char dir[] = "sport-faults-XXXXXX";
    assert(mkdtemp(dir) && !chdir(dir));
    faultsAreBounded();
    painterLeft();
    frameStuck();
    allRefused();
    puts("Sport faults end only the visit, and the painter is started again at most once");
}
