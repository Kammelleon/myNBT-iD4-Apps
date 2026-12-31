// SPDX-License-Identifier: GPL-3.0-only
// whole runs against a pretend car behind the MOST client: one command at most, and none that comes too late
#include "apps/my-dash/switch/test_car_host.hpp"
#include "platform/idrive/page_runtime.hpp"
#include <assert.h>

using page_runtime::now_ms;

enum Setting { drive, flap, map, cooling, look };

static std::string start(Operation& operation, Setting setting, unsigned value) {
    if (setting == flap) return operation.setFlap(Flap(value));
    if (setting == map) return operation.setMap(value);
    if (setting == look) return operation.lookAtMap();
    if (setting == cooling) return operation.setCooling(Cooling(value));
    return operation.setDrive(Drive(value));
}

static void run(const char* expected, Setting setting, unsigned value, unsigned writes, unsigned time_ms = 8000) {
    Tunnel* tunnel = new Tunnel;
    assert(tunnel->open(now_ms() + 4000));
    Operation operation(*tunnel, now_ms() + time_ms);
    const std::string outcome = start(operation, setting, value);
    // a way lost while sending is noticed by either thread, and nothing has left in both cases
    const bool lost = lose_route && !car.writes && (outcome == "no-link" || outcome == "no-answer");
    if ((outcome != expected && !lost) || car.writes != writes) {
        printf("expected %s, found %s after %u writes\n", expected, outcome.c_str(), car.writes);
        assert(false);
    }
    cancelled = 0;
}

static void idle() {
    car = Car();
    car.rpm = 700;
    car.top = 3;
    car.software = 0x10;
}

static bool sent(std::vector<uint8_t> bytes) { return car.last == bytes; }

static void commands() {
    for (unsigned value = 0; value < 3; ++value) {
        idle();
        run("done", flap, value, 1);
        assert(sent({0x12, 0x2F, 0x02, uint8_t(value)}) && car.flap == value);
        idle();
        car.drive = (value + 1) % 3;
        run("done", drive, value, 1);
        assert(sent({0x19, 0x31, 0x01, 0xF0, 0x0A, 0x09, uint8_t(0xC4 + value)}) && car.drive == value);
        run("done", drive, value, 1);  // already there: nothing more is sent
    }
}

// a map needs a standing car, full cooling a running engine
static void mapAndCooling() {
    for (unsigned value = 0; value < maps; ++value) {
        idle();
        car.rpm = 0;
        run("done", map, value, 1);
        assert(sent({0x12, 0x2F, 0x01, uint8_t(value)}));
    }
    idle();
    car.speed = 1;
    run("moving", map, 1, 0);
    car.speed = 0xFF;
    run("no-answer", map, 1, 0);
    run("done", cooling, 1, 1);
    assert(sent({0x12, 0x2F, 0x03, 0x01}));
    car.rpm = 0;
    run("engine-off", cooling, 1, 1);
    run("done", cooling, 0, 2);
    assert(sent({0x12, 0x2F, 0x03, 0x00}));
}

// the active map is read, and read back after a change; without the known unit the acceptance has to do
static void activeMap() {
    static const char* const names[] = {"map-1", "map-2", "map-3", "map-4"};
    for (unsigned value = 0; value < maps; ++value) {
        idle();
        car.map = uint8_t(value);
        run(names[value], look, 0, 0);
    }
    car.keeps = true;
    run("unconfirmed", map, 1, 1);
    car.top = 0;  // the count still has the command of the run before
    run("no-multimap", look, 0, 1);
    run("no-multimap", map, 1, 1);
    car.top = 9;
    run("not-readable", look, 0, 1);
    for (unsigned i = 0; i < 2; ++i) {
        idle();
        car.keeps = true;
        car.no_memory = i;
        car.software += !i;
        run("not-readable", look, 0, 0);
        run("done", map, 1, 1);
    }
}

// a car without the tool, a stopped engine or an unknown drive
static void refusals() {
    idle();
    car.refusal = 0x31;
    run("refused-31", flap, 1, 1);
    run("refused-31", drive, 1, 2);
    idle();
    car.rpm = 0;
    run("engine-off", drive, 1, 0);
    idle();
    car.drive = 7;
    run("mode-unknown", drive, 1, 0);
    idle();
    car.short_by = 1;
    run("mode-unknown", drive, 1, 0);
}

static void unclear() {
    idle();
    car.keeps = true;
    run("unconfirmed", drive, 1, 1);
    idle();
    car.mute_write = true;
    run("no-answer", flap, 1, 1);
    idle();
    car.cancel_in_send = true;
    run("cancelled", flap, 1, 0);
    idle();
    lose_route = true;
    run("no-link", flap, 1, 0);
    lose_route = false;
    idle();
    car.delay_ms = 300;
    run("late", drive, 1, 0, 400);
    idle();
    car.mute = 0x400B;
    run("mode-unknown", drive, 1, 0);
}

int main() {
    alarm(60);
    commands();
    mapAndCooling();
    activeMap();
    refusals();
    unclear();
    puts("map, flap, cooling and drive runs passed");
    fflush(stdout);
    _exit(0);
}
