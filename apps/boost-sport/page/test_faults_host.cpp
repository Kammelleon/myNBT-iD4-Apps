// SPDX-License-Identifier: GPL-3.0-only
// model faults and diagnostic refusals are bounded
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
    readers = bmw::subscriptions = bmw::requests = 0;
}

static void faultsAreBounded() {
    start();
    page_runtime::simulated_ms = 1000;
    bmw::IDispatcher dispatcher;
    bmw::Bundle bundle;
    Page page(dispatcher, "test", bundle, bundle);
    page_runtime::simulated_ms += 3100;
    for (unsigned visit = 0; visit < 3; ++visit) {
        bmw::setFocus(true);
        bmw::dispatch();
        bmw::sample(1234);
        bmw::dispatch();
        assert(bmw::models[35] == 55005);
        bmw::rejected = 1;
        bmw::sample(1235);
        bmw::dispatch();
        assert(bmw::models[32] == 55011 && !present(RAM3_SPORT_WANT));
        bmw::setFocus(false);
    }
    bmw::setFocus(true);
    bmw::dispatch();
    assert(!bmw::queue.load());
    page.close();
    assert(!present("disabled") && !present("active"));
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

static void sharedTimer() {
    start();
    page_runtime::simulated_ms = 1000;
    bmw::IDispatcher dispatcher;
    bmw::Bundle bundle;
    Page page(dispatcher, "test", bundle, bundle);
    page_runtime::simulated_ms += 3100;
    bmw::setFocus(true);
    bmw::dispatch();
    for (unsigned i = 0; i <= 5; ++i) {
        bmw::sample(0, true);
        advance(200);
    }
    bmw::sample(10, true);
    bmw::dispatch();
    assert(bmw::models[36] == 55017);
    bmw::setFocus(false);
    assert(bmw::timerFocus.function(bmw::timerFocus.object, bmw::Parcel(true)));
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
    page.close();
}

int main() {
    char dir[] = "sport-faults-XXXXXX";
    assert(mkdtemp(dir) && !chdir(dir));
    faultsAreBounded();
    allRefused();
    sharedTimer();
    puts("Sport visit faults and diagnostic refusals passed");
}
