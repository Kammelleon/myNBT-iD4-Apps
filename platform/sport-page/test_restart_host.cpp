// SPDX-License-Identifier: GPL-3.0-only
// a reader that keeps ending (ignition off) is tried again after a rest, so the open page gets its values back
#include "platform/sport-page/test_timed_page_host.hpp"

TEST_SPORT_FILES("restart.so", "test-restart");
using namespace sport_page;
using page_runtime::simulated_ms;

struct Panel : Screen {
    unsigned readings() const { return SPORT_KMH; }
    unsigned first() const { return 32; }
    unsigned count() const { return 1; }
    void select(const SportData&, unsigned* ids) { ids[0] = 2; }
    void blank(unsigned* ids) { ids[0] = 1; }
    unsigned wantedDids(uint64_t) const { return 1; }
};

static void step(unsigned ms, unsigned times = 1) {
    for (; times; --times) simulated_ms += ms, bmw::dispatch();
}

int main() {
    char dir[] = "restart-XXXXXX";
    assert(mkdtemp(dir) && !chdir(dir));
    library("restart");
    bmw::expected = 2;
    bmw::IDispatcher dispatcher; bmw::Bundle bundle;
    Panel panel = Panel();
    Page page(dispatcher, "test", bundle, bundle, panel);
    simulated_ms = 4100;
    bmw::setFocus(true);
    bmw::dispatch();
    step(150);
    assert(readers == 1);
    // six starts in a row, then a rest
    step(6600, 5);
    assert(readers == 6);
    step(6600, 4);
    assert(readers == 6);
    step(6600);
    assert(readers == 7);
    // one that stays is left alone
    running = true;
    step(30000, 3);
    assert(readers == 7 && !access(files.want, F_OK));
    // and the next loss is answered with one start per rest
    running = false;
    step(150);
    assert(readers == 8);
    step(6600, 4);
    assert(readers == 8);
    step(6600);
    assert(readers == 9);
    page.close();
    puts("reader restart passed");
}
