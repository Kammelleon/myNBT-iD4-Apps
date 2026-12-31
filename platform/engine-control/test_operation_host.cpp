// SPDX-License-Identifier: GPL-3.0-only
// whole requests against a pretend engine unit: those of MHD and, from test_commands.cpp, requests that last
#include "platform/engine-control/test_engine_host.hpp"
#include "platform/idrive/page_runtime.hpp"
#include <assert.h>
#include <stdio.h>

using page_runtime::now_ms;

// last: what the page is told when a request that lasts has ended
static void run(const char* command, const char* expected, const char* requests, const char* last = "") {
    static Tunnel* tunnel;
    if (!tunnel) assert((tunnel = new Tunnel("TEST"))->open(now_ms() + 4000));
    Operation operation(*tunnel, command, now_ms() + 5000);
    const std::string outcome = operation.run();
    const std::string end = operation.end(outcome, 30);
    if (outcome != expected || sent != requests || end != last)
        printf("%s: %s, %s%s\n", command, outcome.c_str(), sent.c_str(), end.c_str());
    assert(outcome == expected && sent == requests && end == last);
}

#ifdef TEST_MHD
static void cases() {
    // no MultiMap: only the request can be sent
    car(0x0F1910);
    run("look", "is-none", "");
    run("map-2", "done", "12:2F0101 ");
    // the map is read before and after a change
    car(0x0F1910);
    engine.maps = 3;
    run("look", "is-0", "");
    run("map-2", "is-1", "12:2F0101 ");
    run("look", "is-1", "12:2F0101 ");
    engine.keeps_map = true;
    run("map-4", "is-1", "12:2F0101 12:2F0103 ");
    engine.other_tune = true;
    run("look", "not-readable", "12:2F0101 12:2F0103 ");
    // more than the active map can be, and an engine it was not recorded on
    car(0x0F1910);
    engine.maps = 9;
    run("look", "not-readable", "");
    car(0x0F13F0);
    engine.maps = 3;
    run("look", "not-readable", "");
    run("map-2", "done", "12:2F0101 ");
    car(0x0F13F0);
    engine.speed = 1;
    run("map-1", "blocked-moving", "");
    run("flap-closed", "done", "12:2F0202 ");
    car(0x0F1EA0);
    engine.refusal = 0x12;
    run("map-4", "refused-12", "12:2F0103 ");
    car(0x0F1810);
    run("map-1", "unsupported", "");
    car(0x0F1910);
    engine.rpm = 0;
    run("cooling-maximum", "blocked-engine-off", "");
    run("cooling-normal", "done", "12:2F0300 ");
    // the head unit passed it on and the engine unit gave no answer
    car(0x0F1910);
    engine.outer = true;
    run("map-3", "no-answer", "12:2F0102 ");
    // an answer that names another map says nothing about this one
    car(0x0F1910);
    engine.echo_flip = 1;
    run("map-3", "unconfirmed", "12:2F0102 ");
}
#else
static void cases() {
    const std::string s55 = "12:2F60FD0319990AFF ", back = "12:2F60FD00 ", v8 = "12:2F60FD0314FEFFFF ";
    const std::string second = "13:2F60FD0314FEFFFF ", second_back = "13:2F60FD00 ";
    // repeated until the page is left, then the car gets its flap back
    car(0x0F1EA0);
    stop_after = 2;
    run("open", "done", (s55 + s55 + back).c_str(), "released");
    car(0x0F1EA0);
    run("automatic", "done", back.c_str());
    // an engine unit that refuses is told to end it all the same
    car(0x0F1EA0);
    engine.refusal = 0x22;
    run("open", "refused-22", (s55 + back + back + back).c_str());
    car(0x0F1910);
    run("open", "unsupported", "");
    // both engine units of the V8, the first one slow to give its flap back
    car(0x0F1A10);
    engine.second = true;
    engine.slow_ms = 1850;
    stop_after = 3;
    run("open", "done", (v8 + second + v8 + back + second_back).c_str(), "released");
    // left between the two: the second one is not opened any more
    car(0x0F1A10);
    engine.second = true;
    stop_after = 1;
    run("open", "unconfirmed", (v8 + back + second_back).c_str(), "released");
    // one bank alone is no success, and a missing one stops it before anything is sent
    car(0x0F1A10);
    engine.second = engine.stubborn = true;
    run("open", "refused-22", (v8 + second + back + second_back).c_str());
    car(0x0F1A10);
    run("open", "no-answer", "");
    // one bank open that does not take it back is no quiet end
    car(0x0F1A10);
    engine.second = engine.stubborn = engine.keeps = true;
    run("open", "refused-22", (v8 + second + back + second_back + back + second_back + back + second_back).c_str(),
        "unreleased");
    // the way back is tried on the one that is there, and is no success for both
    car(0x0F1A10);
    run("automatic", "unconfirmed", back.c_str());
}
#endif

int main() {
    alarm(60);
    cases();
    puts("engine requests passed");
    fflush(stdout);
    _exit(0);
}
