// SPDX-License-Identifier: GPL-3.0-only
// simulated CDS callbacks, directional memory and display boundaries
#define SPORT_DME_FALLBACK 1
#include "platform/sport-page/test_hmi_host.hpp"
#include "apps/g-force/page/force.hpp"
namespace page_runtime {
static uint64_t simulated_ms = 1000;
static uint64_t testTime() { return simulated_ms; }
}
#define now_ms testTime
#include "platform/sport-page/page.cpp"
#include "platform/sport-page/visit.cpp"
#include "platform/sport-page/subscriptions.cpp"
#include "platform/sport-page/reports.cpp"
#include "platform/sport-page/tick.cpp"
#include "platform/sport-page/settings.cpp"
#undef now_ms

TEST_SPORT_FILES("force.so", "test-force");
using namespace sport_page;
using page_runtime::simulated_ms;

#include "apps/g-force/page/test_meter_host.hpp"

static unsigned logged() {
    FILE* f = fopen(files.page_log, "r");
    unsigned lines = 0;
    for (int c; f && (c = fgetc(f)) != EOF;) lines += c == '\n';
    if (f) fclose(f);
    return lines;
}

static void evidence() {
    Force screen;
    const unsigned before = logged();
    screen.deliver(0, "{\"acceleration\":{\"lateral\":0.2,\"longitudinal\":0}}", 100);
    assert(logged() == before);
    screen.deliver(0, "{\"acceleration\":{\"lateral\":4.12,\"longitudinal\":0}}", 200);
    screen.deliver(0, "{\"acceleration\":{\"lateral\":4.2,\"longitudinal\":0}}", 300);
    assert(logged() == before + 1);
    screen.deliver(1, "{\"acceleratorPedal\":{\"position\":100}}", 400);
    screen.deliver(3, "{\"brakeContact\":1}", 500);
    screen.deliver(3, "{\"brakeContact\":1}", 600);
    assert(logged() == before + 3);
    for (unsigned i = 0; i < 14; ++i) screen.deliver(1, "{\"acceleratorPedal\":{\"position\":101}}", 700 + i);
    assert(logged() == before + 13);
}

static void lifecycle() {
    Force screen;
    bmw::IDispatcher dispatcher;
    bmw::Bundle bundle;
    library("force");
    Page page(dispatcher, "test", bundle, bundle, screen);
    simulated_ms += 3100;
    bmw::setFocus(true);
    bmw::dispatch();
    assert(!screen.readings() && !screen.feed(4) && bmw::subscriptions == 5);
    for (unsigned i = 0; i < 4; ++i) {
        assert(bmw::properties[i].interval_ms == 100 && screen.feed(i)->quiet_ms == 500 && screen.feed(i)->log_text);
        assert(!strcmp(bmw::properties[i].name, screen.feed(i)->property));
    }
    simulated_ms += 2500;
    bmw::dispatch();
    assert(!readers && !bmw::calls && !present(files.want));
    page.close();
}

int main() {
    char dir[] = "force-XXXXXX";
    assert(mkdtemp(dir) && !chdir(dir));
    directions();
    axes();
    controls();
    evidence();
    lifecycle();
    puts("G-Force feeds, peaks, models, log evidence and reader isolation passed");
}
