// SPDX-License-Identifier: GPL-3.0-only
// gearbox lifecycle checks on mock ports and a fake clock
#include "apps/engine-temperatures/gearbox/session.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

using namespace gearbox;
using tunnel::ReaderLock;

namespace {
struct Fake : Ports {
    Record record;
    Stats stats;
    int requests, starts, summaries;
    bool owns, in_flight, start_ok, write_ok;
    ReaderLock::Result lock_result;
    tunnel::Connection link;
    tunnel::Reply reply;

    Fake() : record(), requests(0), starts(0), summaries(0), owns(true), in_flight(false), start_ok(true),
             write_ok(true), lock_result(ReaderLock::Held), link(tunnel::Ready) {}
    ReaderLock::Result lock(long long now_ms, long long deadline_ms) {
        return now_ms >= deadline_ms ? ReaderLock::Busy : lock_result;
    }
    bool held() { return owns; }
    bool start() { ++starts; return start_ok; }
    tunnel::Connection connection() { return link; }
    bool ask(tunnel::Read read, long long) {
        assert(!in_flight && read.ecu == 0x18 && read.did == 0xDA12);
        in_flight = true;
        ++requests;
        return true;
    }
    tunnel::Reply poll(long long) {
        assert(in_flight);
        if (reply.status != tunnel::Waiting) in_flight = false;
        return reply;
    }
    void halt() {}
    bool publish(const Record& next) { record = next; return write_ok; }
    void summary(const Stats& next) { stats = next; ++summaries; }
    void expect(State state, const char* reason) const {
        assert(record.state == state && strcmp(record.reason, reason) == 0);
    }
};

void testProbe(tunnel::Status status, unsigned nrc, const char* reason) {
    Fake f;
    Session s(Options(), 0, f);
    assert(s.tick(0, 0, false));
    f.expect(Waiting, "probe");
    assert(s.tick(1, 0, false) && f.requests == 1);
    f.reply = tunnel::Reply(status);
    f.reply.nrc = nrc;
    assert(!s.tick(2001, 0, false) && f.requests == 1);
    f.expect(Unavailable, reason);
    assert(!s.tick(12001, 0, false) && f.requests == 1);
}

void testCycles() {
    Fake f;
    Session s(Options(), 0, f);
    assert(s.tick(0, 0, false) && s.tick(1, 0, false) && f.requests == 1);
    f.reply.pending = 1;
    assert(s.tick(2001, 0, false) && f.requests == 1);
    f.reply.status = tunnel::Positive;
    f.reply.raw = 0x4A;
    assert(s.tick(3500, 0, false));
    f.expect(Value, "ok");
    assert(f.record.celsius == 26 && f.record.raw == 0x4A && f.record.age_ms == 0);
    assert(s.tick(5000, 0, false) && f.requests == 1);
    assert(s.tick(5001, 0, false) && f.requests == 2);
    f.reply = tunnel::Reply(tunnel::Timeout);
    assert(s.tick(7001, 0, false));
    f.expect(Stale, "timeout");
    assert(f.record.celsius == 26 && f.record.raw == 0x4A && f.record.age_ms == 3501);
    assert(s.tick(10001, 0, false) && f.requests == 3);
    f.reply = tunnel::Reply(tunnel::Positive);
    f.reply.raw = 0xFFFF;
    assert(s.tick(10002, 0, false));
    f.expect(Invalid, "raw-FFFF");
    assert(f.record.raw == 0xFFFF);
    assert(s.tick(15001, 0, false) && f.requests == 4);
    f.reply = tunnel::Reply(tunnel::InnerNegative);
    f.reply.nrc = 0x22;
    assert(!s.tick(15002, 0, false));
    f.expect(Unavailable, "inner-22");
    assert(f.requests == 4);
}

void testRecoveryAndLogging() {
    Fake f;
    Options options;
    options.period_ms = 2000;
    Session s(options, 0, f);
    assert(s.tick(0, 0, false) && s.tick(1, 0, false));
    f.reply = tunnel::Reply(tunnel::Positive);
    f.reply.raw = 8;
    f.reply.took_ms = 30;
    f.reply.pending = 1;
    assert(s.tick(31, 0, false) && f.record.celsius == -40);
    for (int i = 0; i < 4; ++i) {
        const int start_ms = 2031 + 2010 * i;
        assert(s.tick(start_ms, 0, false));
        f.reply = tunnel::Reply(i == 2 ? tunnel::Positive : (i == 0 ? tunnel::Timeout : tunnel::InnerNegative));
        f.reply.nrc = 0x21;
        f.reply.raw = 228;
        f.reply.took_ms = 10;
        assert(s.tick(start_ms + 10, 0, false));
        const char* reason = i == 2 ? "ok" : (i == 0 ? "timeout" : "inner-21");
        f.expect(i == 2 ? Value : Stale, reason);
        if (i == 2) assert(f.record.celsius == 180);
    }
    assert(s.tick(60000, 0, false));
    assert(f.summaries == 1 && f.stats.asked == 5 && f.stats.positive == 2 && f.stats.negative == 2);
    assert(f.stats.pending == 1 && f.stats.timeout == 1);
    assert(f.stats.medianMs() == 10 && f.stats.maxMs() == 30);
}
}

int main() {
    for (int raw = 0; raw < 65536; ++raw)
        assert(celsius(raw) == ((raw + 32768) % 65536) - 32768 - 48);
    testProbe(tunnel::OuterNegative, 0x25, "outer-25");
    testProbe(tunnel::InnerNegative, 0x31, "inner-31");
    testProbe(tunnel::Timeout, 0, "timeout");
    testProbe(tunnel::LinkFailure, 0, "link");
    testCycles();
    testRecoveryAndLogging();
    puts("gearbox probe, cadence, sample handling and statistics passed");
}
