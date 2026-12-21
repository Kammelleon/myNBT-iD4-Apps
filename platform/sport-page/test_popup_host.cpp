// SPDX-License-Identifier: GPL-3.0-only
// the visit goes on below the screen's own popup and ends when the page does not get the focus back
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

TEST_SPORT_FILES("popup.so", "test-popup");
using namespace sport_page;
using page_runtime::simulated_ms;

struct Panel : Screen {
    unsigned want, closed, visits, ready;
    unsigned readings() const { return 0; }
    unsigned first() const { return 32; }
    unsigned count() const { return 1; }
    unsigned image;
    void select(const SportData&, unsigned* ids) { ids[0] = image; }
    void blank(unsigned* ids) { ids[0] = 1; }
    void enter() { ++visits; }
    unsigned firstPopup() const { return 50; }
    unsigned popups() const { return 2; }
    unsigned popup() const { return want; }
    unsigned firstButton(unsigned i) const { return i ? 0 : 57; }
    void popupReady(unsigned i, uint64_t) { ready = i + 1; }
    void popupClosed(unsigned i) { closed = i + 1, want = next; }
    unsigned next;
};

static void step(unsigned times = 1) {
    for (; times; --times) simulated_ms += 150, bmw::dispatch();
}

static void popup(unsigned state, bool shown) {
    assert(bmw::states[state].function(bmw::states[state].object, bmw::Parcel(shown)));
}

// iDrive tells the popup first and the page second, or the other way round
static void open(Panel& panel, unsigned which, bool pageFirst) {
    const unsigned before = bmw::opened;
    panel.want = which;
    step();
    assert(bmw::opened == before + 1 && bmw::openedEvent == 49 + which);
    if (pageFirst) bmw::setFocus(false), step(2);
    popup(51 + which, true);
    if (!pageFirst) bmw::setFocus(false);
}

static bool idle() {
    usleep(20000);
    return !bmw::queue.load();
}

// both orders, one popup after another, all in one visit
static void covered(Panel& panel) {
    for (unsigned order = 0; order < 2; ++order) {
        open(panel, 1, order);
        assert(bmw::openedEvent == 50);
        step(20);
        assert(bmw::openedEvent == 57 && panel.ready == 1);
        panel.want = 2;
        step();
        assert(bmw::closedEvent == 50 && bmw::openedEvent == 51);
        popup(52, false);
        popup(53, true);
        step(20);
        panel.want = 0;
        step();
        assert(bmw::closedEvent == 51);
        popup(53, false);
        bmw::setFocus(true);
        step(10);
        assert(panel.visits == 1 && !panel.closed);
    }
}

// the page does not come back after its popup, or fails below it
static void lost(Panel& panel) {
    // the menu key: the popup goes and the page does not come back, and no other popup opens meanwhile
    open(panel, 1, false);
    panel.next = 2;
    const unsigned sofar = bmw::opened;
    popup(52, false);
    step(5);
    panel.want = panel.next = 0;
    assert(bmw::opened == sofar);
    assert(idle());
    bmw::setFocus(true);
    step();
    assert(panel.visits == 2);
    // a popup that iDrive never shows does not keep a page alive that was left
    panel.want = 1;
    step();
    bmw::setFocus(false);
    const unsigned before = bmw::closed;
    step(5);
    assert(bmw::closed == before + 1 && idle());
    // a page that fails below its popup closes it, and coming back starts a new visit
    panel.want = 0;
    bmw::setFocus(true);
    step();
    open(panel, 1, false);
    panel.image = 3;
    bmw::rejectModel = 32;
    const unsigned visits = panel.visits, shut = bmw::closed;
    step();
    assert(bmw::closed == shut + 1);
    popup(52, false);
    panel.want = 0;
    bmw::rejectModel = 0;
    bmw::setFocus(true);
    step(3);
    assert(panel.visits == visits + 1);
}

int main() {
    char dir[] = "popup-XXXXXX";
    assert(mkdtemp(dir) && !chdir(dir));
    library("popup");
    bmw::expected = 1;
    bmw::IDispatcher dispatcher; bmw::Bundle bundle;
    Panel panel = Panel();
    panel.image = 2;
    Page page(dispatcher, "test", bundle, bundle, panel);
    simulated_ms = 4100;
    bmw::setFocus(true);
    bmw::dispatch();
    covered(panel);
    // Back in the popup
    open(panel, 1, false);
    popup(52, false);
    assert(panel.closed == 1);
    bmw::setFocus(true);
    step(10);
    assert(panel.visits == 1);
    lost(panel);
    page.close();
    puts("popups of a page passed");
}
