// SPDX-License-Identifier: GPL-3.0-only
// interrupted fuel windows and average comparisons
#include "apps/trip-and-fuel/page/trip.hpp"
#include <assert.h>

using namespace trip;

static void boundaries() {
    Counter c = Counter();
    c.push("{\"consumption\":0}", 1);
    c.push("{\"consumption\":62500}", 1501);
    assert(c.count == 2);
    c.push("{\"consumption\":59465}", 3001);
    assert(c.count == 1);
    c.push("{\"consumption\":59466}", 4502);
    assert(c.count == 1);
}

int main() {
    boundaries();
    sport_page::Trip screen;
    unsigned ids[64];
    SportData d = {0, 100, 0, 0, 0, SPORT_KMH};
    screen.deliver(consumption, "{\"consumption\":0}", 1000);
    screen.deliver(consumption, "{\"consumption\":14464}", 3000);
    screen.select(d, ids);
    assert(ids[0] == 55011);
    screen.enter();
    screen.deliver(consumption, "{\"consumption\":4000}", 4000);
    screen.deliver(consumption, "{\"consumption\":3000}", 5000);
    screen.deliver(consumption, "{\"consumption\":6000}", 6000);
    screen.select(d, ids);
    assert(ids[0] == 55011);
    screen.deliver(consumption, "{\"consumption\":9000}", 7000);
    screen.deliver(average, "{\"averageConsumption\":{\"averageConsumption2\":10.8,\"unit\":1}}", 7000);
    screen.select(d, ids);
    assert(ids[5] == 55105 && ids[6] == 55154+253+22);
    screen.deliver(average, "{\"averageConsumption\":{\"averageConsumption2\":10.1,\"unit\":1}}", 7100);
    screen.select(d, ids);
    assert(ids[5] == 55107 && ids[6] == 55154+253+20);
}
