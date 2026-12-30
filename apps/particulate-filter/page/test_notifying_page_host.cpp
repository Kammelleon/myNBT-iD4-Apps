// SPDX-License-Identifier: GPL-3.0-only
// the popup on a page that is not shown, with a pretend car and reader
#define REGENERATION_START_MS 100000000
#define REGENERATION_LOOK_TICK_MS 100000000
#define REGENERATION_REST_TICK_MS 100000000
#include "platform/sport-page/test_timed_page_host.hpp"
#define now_ms testTime
#include "apps/particulate-filter/page/notifying_page.hpp"
#undef now_ms
#include "apps/particulate-filter/sample_channels.hpp"

TEST_SPORT_FILES("lib.so", "TEST");
using namespace sport_page;
using page_runtime::simulated_ms;
namespace filter = particulate;
typedef regeneration_notice::Popup Popup;

static bool exists(const char* path) { return access(path, F_OK) == 0; }

// every channel but the refused ones answers now
static void answer(unsigned state, unsigned requested, unsigned celsius, unsigned refused = 0) {
    FILE* file = fopen(files.did, "w");
    assert(file);
    fprintf(file, SPORT_DID_VERSION "%u", refused);
    for (unsigned i = 0; i < filter::file_lines; ++i) {
        const unsigned raw = i == filter::state_bit ? state : i == filter::requested ? requested :
                             i == filter::exhaust ? filter::exhaust_raw(celsius) : 0;
        const bool off = refused & (1u << i);
        fprintf(file, " %llu %u", off ? 0ull : (unsigned long long)simulated_ms, off ? 0u : raw);
    }
    fprintf(file, "\n");
    fclose(file);
}

static void run(regeneration_notice::Watcher& watcher, unsigned after_ms) {
    simulated_ms += after_ms;
    running = readers > 0 && exists(files.want);
    watcher.run();
}

static void press(const bmw::FocusHandler& handler, bool value) {
    assert(handler.function && handler.function(handler.object, bmw::Parcel(value)));
}

static bmw::IDispatcher dispatcher;
static bmw::Bundle bundle;

static void withoutDiesel() {
    // no diesel table: nothing is registered and nothing asked
    NotifyingFilterPage petrol;
    const filter::SampleScales none("-\n-\n-\n-\n-\n-\n-\n-\n-\n-\n-\n-\n-\n-\n-\n-\n");
    petrol.watcher().useChannels(none.scales);
    Page other(dispatcher, "other", bundle, bundle, petrol);
    assert(!bmw::states[Popup::state].function);
}

static void toldOnce(regeneration_notice::Watcher& watcher) {
    run(watcher, 30000);
    assert(!readers && !exists(files.want));  // engine off
    bmw::sample(800);
    run(watcher, 1000);
    assert(readers == 1 && exists(files.want));
    answer(1, 1, 600);
    run(watcher, 200);
    assert(!bmw::opened);
    simulated_ms += 1500;
    answer(1, 1, 600);
    run(watcher, 100);
    assert(bmw::opened == 1 && bmw::openedEvent == Popup::event && !exists(files.want));
    assert(!strcmp(bmw::texts[Popup::title_model], "Filter regeneration"));

    press(bmw::states[Popup::state], true);
    run(watcher, 19000);
    assert(!bmw::closed);
    run(watcher, 1100);
    assert(bmw::closed == 1 && bmw::closedEvent == Popup::event);
}

static void pageTakesOver(regeneration_notice::Watcher& watcher) {
    run(watcher, 20000);
    run(watcher, 20000);
    assert(exists(files.want));
    bmw::setFocus(true);
    bmw::queue.exchange(0);  // the page's own tick is not run here
    assert(!exists(files.want));
    const unsigned started = readers;
    run(watcher, 40000);
    assert(readers == started);
    bmw::setFocus(false);
}

// armed again by a long stop; the unit refuses its state, so request and temperature decide
static void fallenBack(regeneration_notice::Watcher& watcher) {
    bmw::sample(0);
    run(watcher, 1000);
    bmw::sample(800);
    run(watcher, 301000);
    run(watcher, 1000);
    answer(0, 1, 620, 1u << filter::state_bit);
    run(watcher, 200);
    simulated_ms += 1600;
    answer(0, 1, 620, 1u << filter::state_bit);
    run(watcher, 100);
    assert(bmw::opened == 2);
    press(bmw::states[Popup::state], true);
    press(bmw::actions[Popup::dismiss], true);
    assert(bmw::closed == 2);
}

int main() {
    unlink(files.want);
    unlink(files.did);
    bmw::expected = 1;
    (void)bmw::dispatch;  // the harness has them; no tick of the page is run here
    (void)sport_page::library;
    withoutDiesel();
    NotifyingFilterPage screen;
    regeneration_notice::Watcher& watcher = screen.watcher();
    const filter::SampleScales table;
    watcher.useChannels(table.scales);
    Page page(dispatcher, "filter", bundle, bundle, screen);
    assert(bmw::states[Popup::state].function);
    toldOnce(watcher);
    pageTakesOver(watcher);
    fallenBack(watcher);
    watcher.stop();
    return 0;
}
