// SPDX-License-Identifier: GPL-3.0-only
// Exercise the real page logic without a vehicle, a QNX process or a graphics driver.
#include <stdlib.h>
#include "apps/boost-sport/page/test_hmi_host.hpp"
#include "apps/boost-sport/page/page.cpp"
#include "apps/boost-sport/page/display.cpp"
#include "apps/boost-sport/page/subscriptions.cpp"
#include "apps/boost-sport/page/tick.cpp"

using namespace sport_page;

int main() {
    char dir[] = "sport-page-XXXXXX";
    assert(mkdtemp(dir) && !chdir(dir));
    library("first");
    bmw::IDispatcher dispatcher;
    bmw::Bundle bundle;
    Page page(dispatcher, "test", bundle, bundle);
    usleep(3100000);
    bmw::setFocus(true);
    bmw::dispatch();
    assert(!bmw::calls && present(drawing));
    bmw::sample(4500);
    bmw::dispatch();
    assert(bmw::calls == 5 && bmw::models[55] == 55114);
    bmw::dispatch();
    assert(bmw::calls == 5);
    bmw::blur = true;
    bmw::sample(4501);
    bmw::dispatch();
    assert(bmw::calls == 6 && !present(drawing) && !bmw::queue.load());
    const char settings[] = "rpm=6000\nnm=640\n";
    assert(publish("scales.cfg", "scales.tmp", settings, sizeof settings - 1));
    bmw::blur = false;
    bmw::setFocus(true);
    bmw::dispatch();
    assert(bmw::models[32] == 55011 && bmw::models[55] == 55100);
    assert(bmw::models[59] == 55160 && bmw::models[60] == 55166);
    bmw::sample(800);
    for (unsigned i = 0; i < 100 && !bmw::queue.load(); ++i) usleep(10000);
    bmw::Runnable* stranded = bmw::queue.exchange(0);
    assert(stranded);
    bmw::dispatch();
    assert(bmw::models[34] == 55009 && bmw::models[55] == 55103);
    stranded->run();
    bmw::sample(801);
    bmw::rejected = 3;
    for (int i = 0; i < 3; ++i) bmw::dispatch();
    assert(bmw::models[32] == 55011 && !bmw::rejected);
    page.close();
    usleep(190000);
    assert(!bmw::queue.load());
    puts("Sport changes, re-entry, blur during update and timer shutdown passed");
}
