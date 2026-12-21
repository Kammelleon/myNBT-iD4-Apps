// SPDX-License-Identifier: GPL-3.0-only
// a screen's program gets the tunnel only after the reader, runs once and ends with the visit
#include "platform/sport-page/test_hmi_host.hpp"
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
#include "platform/sport-page/task.cpp"
#include "platform/sport-page/popup.cpp"
#include "platform/sport-page/settings.cpp"
#undef now_ms

TEST_SPORT_FILES("task.so", "test-task");
using namespace sport_page;
using page_runtime::simulated_ms;

static const char* const args[] = {"program", "off", 0};

struct Panel : Screen {
    unsigned pressed, results, unrun, rolls;
    bool wants, cancels;
    unsigned readings() const { return SPORT_KMH; }
    unsigned first() const { return 32; }
    unsigned count() const { return 1; }
    void select(const SportData&, unsigned* ids) { ids[0] = 2; }
    void blank(unsigned* ids) { ids[0] = 1; }
    unsigned wantedDids(uint64_t) const { return 1; }
    unsigned firstPress() const { return 40; }
    unsigned presses() const { return 2; }
    void press(unsigned i, uint64_t) { pressed = i + 1, wants = true; }
    const char* const* task(uint64_t) { const bool now = wants; wants = false; return now ? args : 0; }
    bool cancelTask() const { return cancels; }
    void moves(uint64_t) { ++rolls; }
    void taskEnded(uint64_t, bool ran) { ++results; unrun += !ran; }
};

static void step(unsigned ms = 150, unsigned times = 1) {
    for (; times; --times) simulated_ms += ms, bmw::dispatch();
}

static bool press(unsigned i) { return bmw::actions[i].function(bmw::actions[i].object, bmw::Parcel(true)); }

// a visit that ends before the start leaves nothing behind, one that ends later stops the program
static void visits(const Panel& panel) {
    keepsReading = true;
    press(40);
    step();
    keepsReading = running = false;
    bmw::setFocus(false);
    step(1000);
    bmw::setFocus(true);
    step();
    assert(tasks == 1 && panel.results == 1);
    press(40);
    step(150, 3);
    assert(tasks == 2 && taskRunning);
    const unsigned before = ended;
    bmw::setFocus(false);
    assert(ended == before + 1);
    // the first report of a new visit is not shown, but a rolling car counts
    const unsigned rolls = panel.rolls;
    bmw::sample(4, true);
    assert(panel.rolls == rolls + 1);
    step();
    bmw::setFocus(true);
    step();
    assert(access(files.want, F_OK));
    taskRunning = false;
    step();
    assert(!access(files.want, F_OK) && panel.results == 1);
}

// a reader that does not let go keeps the tunnel, and a car that moves before the start stops everything
static void refusals(Panel& panel) {
    const unsigned before = tasks;
    keepsReading = running = true;
    press(40);
    step(150, 9);
    assert(tasks == before && panel.unrun == 0);
    step(150, 3);
    assert(tasks == before && panel.unrun == 1);
    // one that lets go too late gets no program either
    press(40);
    step(150, 9);
    running = false;
    step(300);
    assert(tasks == before && panel.unrun == 2);
    step();
    running = true;
    press(40);
    step();
    panel.cancels = true;
    step();
    assert(panel.unrun == 3);
    panel.cancels = keepsReading = running = false;
    step();
    assert(tasks == before && !access(files.want, F_OK));
}

int main() {
    char dir[] = "task-XXXXXX";
    assert(mkdtemp(dir) && !chdir(dir));
    library("task");
    bmw::expected = 2;
    bmw::IDispatcher dispatcher; bmw::Bundle bundle;
    Panel panel = Panel();
    Page page(dispatcher, "test", bundle, bundle, panel);
    assert(!press(41) && !panel.pressed);
    simulated_ms = 4100;
    bmw::setFocus(true);
    bmw::dispatch();
    running = true;
    step();
    assert(readers == 1 && !access(files.want, F_OK));
    // the reader loses its demand and is asked to end; the program starts when it is gone
    keepsReading = true;
    assert(press(41) && panel.pressed == 2);
    step(150, 4);
    assert(access(files.want, F_OK) && ended == 1 && !tasks);
    running = false;
    step();
    assert(tasks == 1 && taskArgs == args && ended == 1);
    step();
    assert(readers == 1 && !panel.results);
    // a new speed stops the program at once, without waiting for the next pass
    panel.cancels = true;
    bmw::sample(3, true);
    assert(ended == 2 && panel.rolls == 1);
    bmw::sample(0, true);
    assert(panel.rolls == 1);
    // so does a press that takes the last one back
    press(40);
    assert(ended == 3);
    panel.wants = panel.cancels = taskRunning = false;
    step();
    assert(panel.results == 1);
    step();
    assert(readers == 2 && !access(files.want, F_OK));
    running = true;
    visits(panel);
    refusals(panel);
    page.close();
    puts("task handover passed");
}
