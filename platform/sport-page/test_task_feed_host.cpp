// SPDX-License-Identifier: GPL-3.0-only
// what a screen hears from its own feed can stop its running program, without waiting for the next pass
#include "platform/sport-page/test_timed_page_host.hpp"

TEST_SPORT_FILES("task-feed.so", "test-task-feed");
using namespace sport_page;
using page_runtime::simulated_ms;

static const char* const args[] = {"program", "off", 0};

struct Panel : Screen {
    bool wants, cancels;
    unsigned readings() const { return SPORT_KMH; }
    unsigned first() const { return 32; }
    unsigned count() const { return 1; }
    void select(const SportData&, unsigned* ids) { ids[0] = 2; }
    void blank(unsigned* ids) { ids[0] = 1; }
    const Feed* feed(unsigned i) const {
        static const Feed brake = {"driving.parkingBrake", 200, 1000, true};
        return i ? 0 : &brake;
    }
    void deliver(unsigned, const char* text, uint64_t) { cancels = text && *text == '1'; }
    unsigned firstPress() const { return 40; }
    unsigned presses() const { return 1; }
    void press(unsigned, uint64_t) { wants = true; }
    const char* const* task(uint64_t) { const bool now = wants; wants = false; return now ? args : 0; }
    bool cancelTask() const { return cancels; }
};

static void hear(const char* text) {
    unsigned short payload[8] = {};
    for (unsigned i = 0; text[i]; ++i) payload[i] = text[i];
    for (unsigned i = 0; i < bmw::subscriptions; ++i) {
        const bmw::CdsDelegate feed = bmw::properties[i].handler;
        if (!strcmp(bmw::properties[i].name, "driving.parkingBrake"))
            feed.function(feed.object, bmw::BasicString<unsigned short>(payload));
    }
}

int main() {
    char dir[] = "task-feed-XXXXXX";
    assert(mkdtemp(dir) && !chdir(dir));
    library("task-feed");
    bmw::expected = 3;
    bmw::IDispatcher dispatcher;
    bmw::Bundle bundle;
    Panel panel = Panel();
    Page page(dispatcher, "test", bundle, bundle, panel);
    simulated_ms = 4100;
    bmw::setFocus(true);
    bmw::dispatch();
    bmw::actions[40].function(bmw::actions[40].object, bmw::Parcel(true));
    simulated_ms += 150;
    bmw::dispatch();
    assert(tasks == 1 && taskRunning && !ended);
    hear("2");
    assert(!ended);
    hear("1");
    assert(ended == 1);
    taskRunning = false;
    page.close();
    puts("task stopped by a feed passed");
}
