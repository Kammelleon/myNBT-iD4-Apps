// SPDX-License-Identifier: GPL-3.0-only
// a pretend engine control unit: what is sent, in which order, and what stops the one write
#include "apps/particulate-filter/request/operation.hpp"
#include "apps/particulate-filter/request/test_engine_host.hpp"
#include <assert.h>
#include <stdio.h>

using namespace particulate_request;

static std::string outcome(Engine& engine) { return run(engine, page_runtime::now_ms() + 5000, &yes); }

static void stopped(Engine engine, const char* why) {
    assert(outcome(engine) == why);
    assert(engine.writes.empty());
}

int main() {
    Engine diesel;
    assert(outcome(diesel) == "done");
    assert(diesel.writes.size() == 1);
    const Question& write = diesel.writes[0];
    const uint8_t head[] = {0x2E, 0x5F, 0xB4, 0x04, 0x06, 0x05};
    assert(write.unit == 0x12 && write.size == 100 && !memcmp(write.uds, head, sizeof head));
    for (unsigned i = sizeof head; i < 100; ++i) assert(write.uds[i] == (i == 48 ? 0x4E : i == 49 ? 0x20 : 0));

    Engine newer;
    newer.index = 0x0F1FE8;
    assert(outcome(newer) == "done" && !newer.listed);
    const Question& shorter = newer.writes[0];
    assert(shorter.size == 98);
    for (unsigned i = 3; i < 98; ++i) assert(shorter.uds[i] == (i == 46 ? 0x4E : i == 47 ? 0x20 : 0));

    Engine e;
    e.index = 0x0F1810;  // a petrol unit
    stopped(e, "unsupported");
    e = Engine(); e.index = 0; stopped(e, "no-answer");
    e = Engine(); e.rpm = 0; stopped(e, "blocked-engine-off");
    e = Engine(); e.coolant_c = 74; stopped(e, "blocked-cold");
    // already due, as after a request that a restart made the page forget
    e = Engine(); e.fuel = 20000; stopped(e, "recent");
    e = Engine(); e.lock = 1; stopped(e, "blocked-locked");
    e = Engine(); e.request = 1; stopped(e, "blocked-running");
    e = Engine(); e.mode = 2; stopped(e, "blocked-running");
    e = Engine(); e.mode = 0xFFFFFFFFu; stopped(e, "blocked-unknown");
    e = Engine(); e.silent_did = 0x44C2; stopped(e, "blocked-unknown");
    e = Engine(); assert(run(e, 0, &yes) != "done" && e.writes.empty());
    e = Engine(); assert(run(e, page_runtime::now_ms() + 5000, &no) == "cancelled" && e.writes.empty());

    e = Engine(); e.refuse = 0x22; assert(outcome(e) == "refused-22" && e.writes.size() == 1);
    e = Engine(); e.lose_answer = true; assert(outcome(e) == "unconfirmed" && e.writes.size() == 1);
    e = Engine(); e.ignore_write = true; assert(outcome(e) == "unconfirmed" && e.writes.size() == 1);
    puts("regeneration request tests passed");
    return 0;
}
