// SPDX-License-Identifier: GPL-3.0-only
// gearbox shutdown checks on fake ports and a fake clock
#include "apps/engine-temperatures/gearbox/session.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

using namespace gearbox;
using tunnel::ReaderLock;

namespace {
struct Fake : Ports {
    Record record;
    int requests, starts;
    bool owns, can_lock, start_ok, write_ok, halted;
    tunnel::Connection link;
    Fake() : record(), requests(0), starts(0), owns(true), can_lock(true),
             start_ok(true), write_ok(true), halted(false), link(tunnel::Ready) {}
    ReaderLock::Result lock(long long now_ms, long long deadline_ms) {
        if (now_ms >= deadline_ms) return ReaderLock::Busy;
        return can_lock ? ReaderLock::Held : ReaderLock::Waiting;
    }
    bool held() { return owns; }
    bool start() { ++starts; return start_ok; }
    tunnel::Connection connection() { return link; }
    bool ask(tunnel::Read read, long long) {
        assert(read.ecu == 0x18 && read.did == 0xDA12);
        ++requests;
        return true;
    }
    tunnel::Reply poll(long long) { return tunnel::Reply(); }
    void halt() { halted = true; }
    bool publish(const Record& next) { record = next; return write_ok; }
    void summary(const Stats&) {}
    void expect(const char* reason) const {
        assert(halted && record.state == Unavailable && strcmp(record.reason, reason) == 0);
    }
};

void testBusy() {
    Fake f;
    f.can_lock = false;
    Session s(Options(), 0, f);
    assert(s.tick(0, 0, false) && s.tick(1999, 0, false));
    assert(!s.tick(2000, 0, false) && f.starts == 0 && f.requests == 0);
    f.expect("busy");
}

void testRegistration() {
    Fake f;
    f.link = tunnel::Connecting;
    Session s(Options(), 0, f);
    f.can_lock = false;
    assert(s.tick(0, 0, false) && !f.starts);
    f.can_lock = true;
    assert(s.tick(1000, 0, false) && f.starts == 1);
    assert(s.tick(8999, 0, false) && f.requests == 0);
    assert(!s.tick(9000, 0, false) && f.requests == 0);
    f.expect("link");
}

void testStops() {
    Fake on_signal;
    Session signal(Options(), 0, on_signal);
    assert(signal.tick(0, 0, false) && signal.tick(1, 0, false));
    assert(!signal.tick(2, 0, true) && on_signal.requests == 1);
    on_signal.expect("signal");

    Fake on_idle;
    Options short_idle;
    short_idle.idle_s = 1;
    Session idle(short_idle, 0, on_idle);
    assert(idle.tick(0, 0, false) && idle.tick(1, 0, false));
    assert(idle.tick(1499, 999, false));
    assert(!idle.tick(1500, 1000, false) && on_idle.requests == 1);
    on_idle.expect("idle");

    Fake on_loss;
    Session loss(Options(), 0, on_loss);
    assert(loss.tick(0, 0, false) && loss.tick(1, 0, false));
    on_loss.owns = false;
    assert(!loss.tick(2, 0, false) && on_loss.requests == 1);
    on_loss.expect("busy");

    Fake on_write;
    on_write.write_ok = false;
    Session write(Options(), 0, on_write);
    assert(!write.tick(0, 0, false) && write.outputFailed() && !on_write.starts);
}
}

int main() {
    testBusy();
    testRegistration();
    testStops();
    puts("gearbox busy, registration, idle, signal and lock loss exits passed");
}
