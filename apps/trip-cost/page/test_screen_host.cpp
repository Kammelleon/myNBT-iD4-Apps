// SPDX-License-Identifier: GPL-3.0-only
// the page: its images for known amounts, and a price that is pressed, shown and saved
#include "platform/sport-page/test_timed_page_host.hpp"
#include "apps/trip-cost/home.h"
#undef COST_HOME
#define COST_HOME "."
#include "apps/trip-cost/page/screen.hpp"
#include <assert.h>

TEST_SPORT_FILES("cost.so", "test-cost");
using page_runtime::simulated_ms;

static unsigned at(const unsigned* ids, unsigned model) { return ids[model - 32]; }

static void images() {
    using namespace cost;
    Costs c = Costs(Values(), SportData(), 0, units::metric_units());
    const Models empty(c, 0, units::metric_units());
    assert(at(empty.ids, 32) == digits_92 + 10 && at(empty.ids, 33) == digits_92 + 11);
    assert(at(empty.ids, 36) == digits_92 + 22 && at(empty.ids, 37) == digits_92 + 11);
    assert(at(empty.ids, 42) == bar && at(empty.ids, 72) == bar_split && at(empty.ids, 68) == digits_price + 10);
    c.trip = 2895, c.now10 = 84, c.average10 = 93, c.distance = 312, c.used10 = 200, c.hour = 807, c.fill = 3480;
    const Models m(c, 145, units::metric_units());
    // 28.95
    assert(at(m.ids, 34) == digits_92 + 11 && at(m.ids, 33) == digits_92 + 2 && at(m.ids, 32) == digits_92 + 8);
    assert(at(m.ids, 36) == digits_92 + 12 + 9 && at(m.ids, 37) == digits_92 + 5);
    assert(at(m.ids, 38) == digits_56 + 8 && at(m.ids, 40) == digits_56 + 12 + 4 && at(m.ids, 42) == bar + 17);
    assert(at(m.ids, 49) == digits_48 + 3 && at(m.ids, 47) == digits_48 + 2 && at(m.ids, 57) == digits_48 + 12);
    assert(at(m.ids, 59) == digits_56 + 8 && at(m.ids, 61) == digits_56 + 12 && at(m.ids, 62) == digits_56 + 7);
    assert(at(m.ids, 68) == digits_price + 1 && at(m.ids, 69) == digits_price + 12 + 4);
    assert(at(m.ids, 70) == digits_price + 5);
    c.trip = 1234567, c.now10 = 1000;
    const Models full(c, 145, units::resolve(units::imperial, units::Car()));
    for (unsigned i = 0; i < 4; ++i) assert(at(full.ids, 32 + i) == digits_92 + 9);
    assert(at(full.ids, 42) == bar + 40 && at(full.ids, 40) == digits_56 + 12 + 9);
    assert(at(full.ids, 41) == per_hundred + 1 && at(full.ids, 52) == distance_unit + 1);
    assert(at(full.ids, 58) == volume_unit + 1);
}

static void pressButton(unsigned action) {
    assert(bmw::actions[action].function(bmw::actions[action].object, bmw::Parcel(true)));
}

static void step(unsigned ms) {
    simulated_ms += ms;
    bmw::dispatch();
}

static unsigned saved(const char* path = "price") { return cost::readNumber(path, 1, 999); }

// without a tank chosen the page learns it from the gauge; a chosen one wins
static void tank(sport_page::TripCost& screen) {
    unsigned ids[64];
    const char* const full = "{\"fuel\":{\"range\":800,\"tanklevel\":57,\"reserve\":0}}";
    const char* const used = "{\"fuel\":{\"range\":500,\"tanklevel\":33,\"reserve\":0}}";
    screen.enter();
    screen.deliver(cost::fuel, used, 1000);
    screen.expire(1000);
    screen.select(SportData(), ids);
    assert(at(ids, 63) == cost::digits_56 + 10);
    for (unsigned i = 0; i < 5; ++i) screen.deliver(cost::fuel, full, 2000);
    screen.expire(2000);
    assert(saved("fullest") == 57);
    screen.enter();
    screen.deliver(cost::fuel, used, 3000);
    screen.expire(3000);
    screen.select(SportData(), ids);
    // 24 litres at 1.50
    assert(at(ids, 64) == cost::digits_56 + 3 && at(ids, 63) == cost::digits_56 + 6);
    assert(cost::writeNumber(".", "tank", "tank.tmp", 63));
    screen.enter();
    screen.deliver(cost::fuel, used, 4000);
    screen.expire(4000);
    screen.select(SportData(), ids);
    assert(at(ids, 64) == cost::digits_56 + 4 && at(ids, 63) == cost::digits_56 + 5);
}

int main() {
    images();
    char dir[] = "trip-cost-XXXXXX";
    assert(mkdtemp(dir) && !chdir(dir));
    sport_page::library("cost");
    bmw::expected = 6;
    bmw::IDispatcher dispatcher;
    bmw::Bundle bundle;
    sport_page::TripCost screen;
    sport_page::Page page(dispatcher, "test", bundle, bundle, screen);
    simulated_ms = 4100;
    bmw::setFocus(true);
    bmw::dispatch();
    // an empty page is what the description installed
    assert(!bmw::models[68] && !saved());
    pressButton(22);
    step(150);
    assert(bmw::models[68] == cost::digits_price + 1 && bmw::models[69] == cost::digits_price + 12 + 5 && !saved());
    pressButton(23);
    step(150);
    assert(bmw::models[69] == cost::digits_price + 12 + 4 && bmw::models[70] == cost::digits_price + 9 && !saved());
    step(500);
    assert(saved() == 149);
    // left before the write: the next visit still has the press and saves it
    pressButton(22);
    bmw::setFocus(false);
    bmw::dispatch();
    assert(saved() == 149);
    simulated_ms += 10000;
    bmw::setFocus(true);
    bmw::dispatch();
    assert(bmw::models[69] == cost::digits_price + 12 + 5 && saved() == 150);
    page.close();
    tank(screen);
    puts("Trip Cost page passed");
}
