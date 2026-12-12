// SPDX-License-Identifier: GPL-3.0-only
// fake-clock coverage of clear interlocks and paging
#include "apps/fault-codes/page/cds_samples.hpp"
#include "apps/fault-codes/page/paging.hpp"
#include <assert.h>

using namespace faults;

static void stationary(Permission& permission, uint64_t stamp) {
    permission.samples[0] = decodeSample("{\"RPMSpeed\":0}", 0, stamp);
    permission.samples[1] = decodeSample("{\"speedActual\":0}", 1, stamp);
}

static void confirm(Permission& permission, Unit unit, uint64_t confirmed, uint64_t pressed) {
    permission.visit(unit, confirmed);
    permission.press(unit, pressed);
}

static void confirmation() {
    const uint64_t now = 100000;
    Permission permission(1);
    stationary(permission, now);
    permission.read(head, ok, now - 1);
    assert(permission.take(head, now, false));
    permission.visit(head, now - 1);
    assert(permission.take(head, now, false));
    confirm(permission, engine, now - 2, now - 1);
    assert(permission.take(head, now, false));
    confirm(permission, head, now - 60000, now - 1);
    assert(permission.take(head, now, false));
    confirm(permission, head, now - 60001, now - 1);
    assert(permission.take(head, now, false));
    confirm(permission, head, now - 5000, now - 2000);
    assert(permission.take(head, now, false));
    confirm(permission, head, now - 59999, now - 1);
    assert(!permission.take(head, now, false));
    assert(permission.take(head, now, false));
    confirm(permission, head, now - 2, now - 1);
    permission.leave();
    assert(permission.take(head, now, false));
    assert(permission.take(all, now, false));
}

static void readAndCooldown() {
    const uint64_t now = 400000;
    Permission permission(now - 30000);
    stationary(permission, now);
    confirm(permission, head, now - 1, now);
    permission.read(engine, ok, now - 1);
    assert(permission.take(head, now, false));
    const Status rejected[] = {missing, busy, no_reply, refused, incomplete};
    for (unsigned i = 0; i < sizeof rejected / sizeof *rejected; ++i) {
        permission.read(head, rejected[i], now - 1);
        confirm(permission, head, now - 1, now);
        assert(permission.take(head, now, false));
    }
    permission.read(head, ok, now - 300000);
    confirm(permission, head, now - 1, now);
    assert(permission.take(head, now, false));
    permission.read(head, ok, now - 299999);
    confirm(permission, head, now - 1, now);
    assert(permission.take(head, now, true));
    assert(permission.take(head, now, false));
    confirm(permission, head, now - 1, now);
    assert(!permission.take(head, now, false));
    permission.started(head, now);
    confirm(permission, head, now + 60000, now + 60000);
    stationary(permission, now + 60000);
    assert(permission.take(head, now + 60000, false));
    permission.read(engine, ok, now + 59999);
    confirm(permission, engine, now + 59999, now + 59999);
    stationary(permission, now + 59999);
    assert(permission.take(engine, now + 59999, false));
    confirm(permission, engine, now + 60000, now + 60000);
    assert(!permission.take(engine, now + 60000, false));
}

static void samples() {
    const uint64_t now = 100000;
    Permission permission(now - 29999);
    permission.read(engine, ok, now - 1);
    stationary(permission, now);
    confirm(permission, engine, now - 1, now);
    assert(permission.take(engine, now, false));
    for (unsigned i = 0; i < 2; ++i) {
        const char* const stopped[] = {"{ \"RPMSpeed\" : 0 }", "{\"speedActual\":0}"};
        const char* const moving[] = {"{\"RPMSpeed\":815}", "{\"speedActual\":12}"};
        const char* const invalid[] = {"{\"RPMSpeed\":null}", "{\"speedActual\":0.0}"};
        const uint64_t later = now + 100;
        stationary(permission, later);
        permission.samples[i] = decodeSample(invalid[i], i, later);
        assert(permission.samples[i].value < 0);
        confirm(permission, engine, now, later);
        assert(permission.take(engine, later, false));
        permission.samples[i] = decodeSample(moving[i], i, later);
        confirm(permission, engine, now, later);
        assert(permission.take(engine, later, false));
        permission.samples[i] = decodeSample(stopped[i], i, later - 5001);
        confirm(permission, engine, now, later);
        assert(permission.take(engine, later, false));
        permission.samples[i] = decodeSample(stopped[i], i, later - 5000);
        confirm(permission, engine, now, later);
        assert(!permission.take(engine, later, false));
    }
}

static void motion() {
    const uint64_t now = 100000;
    const char* const moving[] = {"{\"RPMSpeed\":815}", "{\"speedActual\":12}"};
    for (unsigned i = 0; i < 2; ++i) {
        Permission permission(1);
        permission.read(engine, ok, now - 10000);
        stationary(permission, now);
        permission.sample(i, decodeSample(moving[i], i, now - 9999));
        permission.sample(i, decodeSample(i ? "{\"speedActual\":0}" : "{\"RPMSpeed\":0}", i, now));
        assert(permission.samples[i].value == 0 && permission.samples[i].motion_ms == now - 9999);
        confirm(permission, engine, now, now);
        assert(permission.take(engine, now, false));
        confirm(permission, engine, now, now);
        assert(!permission.take(engine, now + 1, false));
    }
}

static void paging() {
    assert(!range(0, 0).more && range(0, 0).last == 0);
    assert(range(0, 15).last == 15 && !range(0, 15).more);
    assert(range(0, 16).more && range(1, 16).first == 15 && range(1, 16).last == 16);
    for (unsigned i = 0; i < 4; ++i) {
        const Range rows = range(i, 64);
        assert(rows.first == i * 15 && rows.last == (i + 1) * 15 && rows.more);
    }
    assert(range(4, 64).first == 60 && range(4, 64).last == 64 && !range(4, 64).more);
    assert(range(5, 65).first == 64 && range(5, 65).last == 64);
}

int main() {
    confirmation();
    readAndCooldown();
    samples();
    motion();
    paging();
}
