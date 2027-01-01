// SPDX-License-Identifier: GPL-3.0-only
// labels, ticks, hidden components and drawn pictures: sent once, again after a change or, but for pictures, a refusal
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

TEST_SPORT_FILES("native.so", "test-native");
using namespace sport_page;
using page_runtime::simulated_ms;

struct Panel : Screen {
    const char* words[2];
    bool on, hidden;
    unsigned drawing, shows;
    unsigned event;
    unsigned readings() const { return 0; }
    unsigned first() const { return 32; }
    unsigned count() const { return 1; }
    void select(const SportData&, unsigned* ids) { ids[0] = 2; }
    void blank(unsigned* ids) { ids[0] = 1; }
    unsigned firstText() const { return 300; }
    unsigned texts() const { return 2; }
    const char* text(unsigned i) const { return words[i]; }
    unsigned firstTick() const { return 310; }
    unsigned ticks() const { return 1; }
    bool tick(unsigned) const { return on; }
    unsigned firstPart() const { return 330; }
    unsigned parts() const { return 2; }
    bool part(unsigned i) const { return !i || !hidden; }
    unsigned picture() const { return drawing; }
    void showPicture(bmw::PluginApp&) { ++shows; }
    unsigned drawn() {
        const unsigned once = event;
        event = 0;
        return once;
    }
};

// a new visit selects again; what iDrive already shows stays
static void step() {
    simulated_ms += 500;
    bmw::setFocus(false);
    bmw::setFocus(true);
    bmw::dispatch();
}

static void pictures(Panel& panel) {
    assert(!panel.shows);
    panel.drawing = 1;
    step();
    step();
    assert(panel.shows == 1);
    panel.drawing = 2;
    step();
    assert(panel.shows == 2);
}

int main() {
    char dir[] = "native-XXXXXX";
    assert(mkdtemp(dir) && !chdir(dir));
    library("native");
    bmw::expected = 1;
    bmw::IDispatcher dispatcher;
    bmw::Bundle bundle;
    Panel panel = Panel();
    panel.words[0] = "All-wheel drive.";
    panel.words[1] = "986 Nm";
    panel.on = true;
    Page page(dispatcher, "test", bundle, bundle, panel);
    simulated_ms = 4100;
    bmw::setFocus(true);
    bmw::dispatch();
    assert(bmw::models[32] == 2 && !strcmp(bmw::texts[300], "All-wheel drive."));
    assert(!strcmp(bmw::texts[301], "986 Nm") && bmw::ticks[310] && bmw::textCalls == 2);
    // nothing changed, nothing sent; then only the changed label and the tick
    step();
    assert(bmw::textCalls == 2);
    panel.words[1] = "0 Nm";
    panel.on = false;
    step();
    assert(bmw::textCalls == 3 && !strcmp(bmw::texts[301], "0 Nm") && !bmw::ticks[310]);
    // a refused label is sent again on the next pass
    panel.words[0] = "Rear-wheel drive.";
    bmw::rejectModel = 300;
    step();
    assert(!strcmp(bmw::texts[300], "All-wheel drive."));
    bmw::rejectModel = 0;
    step();
    assert(!strcmp(bmw::texts[300], "Rear-wheel drive."));
    // enabled and visible go together, and only for the component that changed
    assert(bmw::partCalls == 4 && bmw::parts[330] == 10 && bmw::parts[331] == 10);
    panel.hidden = true;
    step();
    assert(bmw::partCalls == 6 && bmw::parts[330] == 10 && !bmw::parts[331]);
    panel.hidden = false;
    step();
    assert(bmw::partCalls == 8 && bmw::parts[331] == 10);
    assert(!bmw::opened);
    panel.event = 60;
    step();
    step();
    assert(bmw::opened == 1 && bmw::openedEvent == 60);
    pictures(panel);
    page.close();
    puts("native labels, ticks, parts and pictures passed");
}
