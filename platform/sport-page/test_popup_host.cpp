// SPDX-License-Identifier: GPL-3.0-only
// the visit goes on below the screen's own popup and ends when the page does not get the focus back
#include "platform/sport-page/test_timed_page_host.hpp"
#include "platform/sport-page/test_popup_panel_host.hpp"

TEST_SPORT_FILES("popup.so", "test-popup");
using namespace sport_page;
using page_runtime::simulated_ms;

static void step(unsigned times = 1) {
    for (; times; --times) simulated_ms += 150, bmw::dispatch();
}

static void popup(unsigned state, bool shown) {
    assert(bmw::states[state].function(bmw::states[state].object, bmw::Parcel(shown)));
}

// iDrive tells the popup first and the page second, or the other way round
static void open(Panel& panel, unsigned which, bool pageFirst) {
    const unsigned before = bmw::opened;
    panel.want = which, step();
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
        // a covered popup can come back over its replacement
        const unsigned closed = bmw::closed;
        popup(52, true);
        assert(bmw::closed == closed + 1 && bmw::closedEvent == 50);
        popup(52, false);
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
    assert(bmw::opened == sofar && idle());
    const unsigned closed = bmw::closed;
    popup(52, true);
    assert(bmw::closed == closed + 1 && bmw::closedEvent == 50 && idle());
    popup(52, false);
    bmw::setFocus(true);
    step();
    assert(panel.visits == 2);
    // a popup that iDrive never shows does not keep a page alive that was left
    panel.want = 1, step();
    bmw::setFocus(false);
    const unsigned before = bmw::closed;
    step(5);
    assert(bmw::closed == before + 1 && idle());
    // nor does it delay the end of a visit once it is overdue
    bmw::setFocus(true), step();
    panel.want = 1, step(6);
    bmw::setFocus(false), step();
    assert(bmw::closed == before + 2 && idle());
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
    // a popup that shows releases the start
    panel.go = true, panel.want = 1;
    step(3);
    assert(!tasks);
    popup(52, true);
    bmw::setFocus(false);
    step();
    assert(tasks == 1);
    taskRunning = false;
    popup(52, false);
    bmw::setFocus(true), step(2);
    // Back in the popup
    open(panel, 1, false);
    popup(52, false);
    assert(panel.closed == 1);
    bmw::setFocus(true);
    step(10);
    assert(panel.visits == 1);
    lost(panel);
    // duplicate focus reports cannot extend the one second wait for a popup
    panel.go = true, panel.want = 1;
    step();
    for (unsigned i = 0; i < 6; ++i) popup(52, false), step();
    assert(tasks == 1);
    step();
    assert(tasks == 2);
    page.close();
    puts("popups of a page passed");
}
