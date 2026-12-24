// SPDX-License-Identifier: GPL-3.0-only
// the wait under a native warning and a switch that never releases the tunnel
#include "platform/sport-page/test_timed_page_host.hpp"
#include "apps/xdrive/page/test_car_host.hpp"

TEST_SPORT_FILES("wait.so", "test-wait");
using namespace sport_page;
using page_runtime::simulated_ms;

static void step(unsigned ms = 150) {
    simulated_ms += ms;
    bmw::dispatch();
}

static void press(unsigned button) {
    const bmw::FocusHandler& action = bmw::actions[40 + button];
    assert(action.function(action.object, bmw::Parcel(true)));
}

static void popup(Popup which, bool shown) {
    const bmw::FocusHandler& state = bmw::states[52 + which];
    assert(state.function(state.object, bmw::Parcel(shown)));
}

static void warning(XDrive& page, bool exitsEarly) {
    const unsigned expected = tasks + 1;
    identify(page, simulated_ms);
    read(page, simulated_ms + 100, 1, 0x20);
    step();
    press(OffButton);
    step();
    popup(ask_popup, true);
    bmw::setFocus(false);
    step(450);
    step(550);
    press(SwitchButton);
    step();
    popup(ask_popup, false);
    popup(wait_popup, true);
    step();
    assert(tasks == expected && taskRunning && !strcmp(taskArgs[1], "off"));
    step(2300);
    popup(wait_popup, false);
    outcome(taskArgs[3], "done");
    if (exitsEarly) {
        taskRunning = false;
        step(300);
        assert(page.popup() == reason_popup && !page.cancelTask());
    }
    step(exitsEarly ? 480 : 780);
    assert(!bmw::queue.load() && page.cancelTask() == !exitsEarly);
    const unsigned closed = bmw::closed;
    simulated_ms += 1250;
    popup(wait_popup, true);
    assert(bmw::closed == closed + 1 && bmw::closedEvent == 51);
    popup(wait_popup, false);
    bmw::setFocus(true);
    step();
    assert(page.popup() == no_popup && tasks == expected);
    expect(page, simulated_ms, "Checking...", Doubt, Neither, Dark);
    assert(!strcmp(bmw::texts[222], "Not confirmed"));
    taskRunning = false;
    step();
}

static void confirmRear(XDrive& page) {
    identify(page, simulated_ms);
    page.didReply(Function, 0, simulated_ms + 100);
    step();
    expect(page, simulated_ms, "Checking...", Doubt, Neither, Dark);
    assert(!strcmp(bmw::texts[222], "Not confirmed"));
    page.didReply(Target, 0x09C4E80F, simulated_ms + 100);
    step();
    expect(page, simulated_ms, Rwd, "", Off, Rear);
    assert(!strcmp(bmw::texts[222], "RWD"));
}

static void hung(XDrive& page) {
    press(OnButton);
    step();
    popup(wait_popup, true);
    bmw::setFocus(false);
    step();
    assert(tasks == 3 && taskRunning && !strcmp(taskArgs[1], "on"));
    outcome(taskArgs[3], "done");
    const unsigned starts = readers;
    step(20000);
    step();
    assert(bmw::closedEvent == 51 && bmw::openedEvent == 52 && page.popup() == reason_popup);
    assert(!strcmp(bmw::texts[224], "xDrive") && !strcmp(bmw::texts[225], Doubt));
    assert(!bmw::ticks[230] && !bmw::ticks[231] && bmw::models[200] == Dark);
    popup(wait_popup, false);
    popup(reason_popup, true);
    step(11000);
    assert(taskRunning && readers == starts && access(files.want, F_OK));
    expect(page, simulated_ms, "No xDrive data.", Doubt, Neither, Dark);
    taskRunning = false;
    step();
    assert(readers == starts + 1 && !access(files.want, F_OK));
    running = true;
    identify(page, simulated_ms);
    read(page, simulated_ms + 100, 1, 0x20);
    step();
    assert(page.popup() == no_popup && bmw::closedEvent == 52 && tasks == 3);
    expect(page, simulated_ms, Awd, "", On, Both);
}

static void busy(XDrive& page) {
    popup(reason_popup, false);
    bmw::setFocus(true);
    step();
    read(page, simulated_ms + 100, 0, 0xE8);
    step();
    keepsReading = true;
    press(OnButton);
    step();
    popup(wait_popup, true);
    step();
    step(8000);
    step();
    assert(tasks == 3 && page.popup() == reason_popup && !strcmp(page.text(5), "Diagnosis is busy."));
    assert(!strcmp(page.text(1), "") && !page.tick(0) && !page.tick(1));
}

int main() {
    char dir[] = "wait-XXXXXX";
    assert(mkdtemp(dir) && !chdir(dir));
    library("wait");
    bmw::expected = 3;
    bmw::IDispatcher dispatcher;
    bmw::Bundle bundle;
    XDrive screen;
    Page page(dispatcher, "test", bundle, bundle, screen);
    bmw::setFocus(true);
    step(3100);
    warning(screen, true);
    confirmRear(screen);
    bmw::setFocus(false);
    bmw::setFocus(true);
    step();
    warning(screen, false);
    confirmRear(screen);
    hung(screen);
    busy(screen);
    page.close();
    puts("xDrive wait and recovery passed");
}
