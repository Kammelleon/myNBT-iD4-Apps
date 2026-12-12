// SPDX-License-Identifier: GPL-3.0-only
// Check recovery with the actual page guard in a temporary directory.
#include <stdlib.h>
#include "apps/boost-sport/page/test_hmi_host.hpp"
#include "apps/boost-sport/page/page.cpp"
#include "apps/boost-sport/page/subscriptions.cpp"
#include "apps/boost-sport/page/tick.cpp"

static Request input() {
    Request msg;
    int fd = open(RAM3_SPORT_INPUT, O_RDONLY);
    assert(fd >= 0);
    assert(read(fd, &msg, sizeof msg) == sizeof msg);
    close(fd);
    return msg;
}

static void rpmValue(int rpm) {
    char text[64];
    unsigned short payload[64] = {};
    snprintf(text, sizeof text, "{\"RPMSpeed\":%d}", rpm);
    for (unsigned i = 0; text[i]; ++i) payload[i] = text[i];
    bmw::BasicString<unsigned short> str(payload);
    bmw::rpm.function(bmw::rpm.object, str);
}

int main() {
    using namespace sport_page;
    char dir[] = "sport-XXXXXX";
    assert(mkdtemp(dir) && !chdir(dir));
    assert(!allow());
    assert(page_guard::mark(".", "armed", "armed.tmp"));
    assert(allow() && page_guard::prove(guard));
    assert(beginSession());
    assert(!unlink(RAM3_SPORT_LOADED));
    assert(!allow() && access("disabled", F_OK) == 0);
    assert(!unlink("disabled") && !unlink("attempt") && !unlink("active"));
    assert(!unlink(RAM3_SPORT_LOADED));
    assert(allow());
    bmw::IDispatcher dispatcher;
    bmw::Bundle bundle;
    Page page(dispatcher, "test", bundle, bundle);
    // the proof is asked for on elapsed time and runs on the dispatcher
    page.schedule();
    bmw::dispatch();
    assert(access("attempt", F_OK) != 0);
    usleep(3100000);
    bmw::setFocus(true);
    bmw::dispatch();
    assert(bmw::subscriptions == 4 && bmw::requests == 1);
    rpmValue(900);
    bmw::dispatch();
    const SportData fresh = input().data;
    assert(fresh.rpm == 900 && (fresh.valid & SPORT_RPM) && bmw::requests == 1);
    // a value that stays quiet is asked for again
    for (unsigned i = 0; i < 9; ++i) bmw::dispatch();
    assert(bmw::requests == 2);
    bmw::setFocus(false);
    bmw::dispatch();
    bmw::setFocus(true);
    bmw::dispatch();
    assert(!(input().data.valid & SPORT_RPM) && bmw::requests == 3);
    bmw::setFocus(false);
    bmw::dispatch();
    page.close();
    assert(!bmw::subscriptions && access("active", F_OK) != 0);
    assert(!unlink(RAM3_SPORT_LOADED));
    assert(allow());
    puts("PASS interrupted visit after proof, CDS subscription, quiet value, new visit, clean exit and next startup");
}
