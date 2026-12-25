// SPDX-License-Identifier: GPL-3.0-only
// whole runs against a pretend car behind the MOST client: one write at most, and none that comes too late
#include "apps/xdrive/switch/test_car_host.hpp"
#include "platform/idrive/page_runtime.hpp"
#include <assert.h>

using page_runtime::now_ms;

// true when every question was answered, so that nothing can come late
static bool run(const char* expected, bool on, unsigned writes, unsigned time_ms = 5000) {
    Tunnel* tunnel = new Tunnel;
    assert(tunnel->open(now_ms() + 4000));
    Operation operation(*tunnel, on, now_ms() + time_ms);
    const std::string outcome = operation.run();
    // a way lost while sending is noticed by either thread, and nothing has left in both cases
    const bool lost = lose_route && !car.writes && (outcome == "no-link" || outcome == "unconfirmed");
    if ((outcome != expected && !lost) || car.writes != writes) {
        printf("expected %s, found %s after %u writes\n", expected, outcome.c_str(), car.writes);
        assert(false);
    }
    cancelled = 0;
    return !tunnel->quietFrom();
}

static void park(uint8_t function, uint8_t request) {
    car = Car();
    car.function = function;
    car.request = request;
    car.off_request = 0xE8;
    car.gear = 1;
    car.dsc = 0x0F1BD0;
}

// a transfer case that reports 0210 is ready, one that protects itself is not
static void serviceStates() {
    park(1, 0x20);
    car.service_flags = 0x10;
    run("done", false, 1);
    park(1, 0x20);
    car.service_flags = 0x30;
    run("blocked-transfer-case-protected", false, 0);
    // a head unit whose MOST server is a version older costs a second and no more
    park(1, 0x20);
    car.of_2012 = true;
    run("done", false, 1);
    run("done", true, 2);
}

static void unclearOutcomes() {
    // no acknowledgement: what the car reports decides, and nothing is written again
    park(1, 0x20);
    car.mute_write = true;
    run("done", false, 1);
    park(1, 0x20);
    car.keeps = true;
    run("unconfirmed", false, 1);
    park(1, 0x20);
    car.cancel_at_speed = true;
    run("cancelled", false, 0);
    park(1, 0x20);
    car.cancel_in_send = true;
    run("cancelled", false, 0);
    // the tunnel moves to another address while the message is made
    park(1, 0x20);
    lose_route = true;
    run("no-link", false, 0);
    lose_route = false;
    // a read-back without an answer ends there, because a late one could pass for the next
    park(1, 0x20);
    car.mute_after = true;
    const uint64_t written = now_ms();
    assert(!run("unconfirmed", false, 1) && now_ms() - written < 2500);
    park(1, 0x20);
    run("late", false, 0, 300);
    // answers that take too long are stale before the write could leave
    park(1, 0x20);
    car.delay_ms = 400;
    run("late", false, 0, 9000);
    serviceStates();
}

int main() {
    alarm(60);
    park(1, 0x20);
    assert(run("done", false, 1) && run("already", false, 1));
    run("done", true, 2);
    // the control units of an X3 F25, with replies in parts
    park(1, 0x20);
    car.dsc = 0x0F1620;
    car.off_request = 0x28;
    car.split = true;
    run("done", false, 1);
    run("done", true, 2);
    park(1, 0x20);
    car.gear = 4;
    run("blocked-not-in-park", false, 0);
    park(1, 0x20);
    car.dsc = 0x0F2100;
    run("unsupported", false, 0);
    park(1, 0x20);
    car.refusal = 0x22;
    car.keeps = true;
    run("refused-22", false, 1);
    unclearOutcomes();
    // a silent selector is not asked again: its late P could belong to the time before the lever moved
    park(1, 0x20);
    car.mute = 0xDA27;
    assert(!run("blocked-selector-unknown", false, 0));
    park(0, 0xE8);
    car.mute = 0x4004;
    run("done", true, 1);
    // without the transfer case only the way back is open, and its result stays unconfirmed
    park(1, 0x20);
    car.silent_unit = transfer_case;
    assert(!run("no-answer", false, 0));
    car.function = 0;
    run("unconfirmed", true, 1);
    assert(car.function == 1);
    car = Car();
    park(0, 0xE8);
    car.silent_unit = gearbox;
    assert(!run("no-answer", true, 0));
    park(1, 0x20);
    car.pending = 0x4004;
    const uint64_t from = now_ms();
    run("late", false, 0, 2000);
    assert(now_ms() - from < 2500);
    puts("switching runs passed");
    fflush(stdout);
    _exit(0);
}
