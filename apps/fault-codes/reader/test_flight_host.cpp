// SPDX-License-Identifier: GPL-3.0-only
// host test of the outstanding read and its deadline
#include "apps/fault-codes/reader/flight.hpp"
#include <assert.h>
#include <stdio.h>

using namespace faults;

static const unsigned target = 0x0123;

static std::vector<uint8_t> reply(unsigned ecu, const std::vector<uint8_t>& uds) {
    const uint8_t head[] = {0xF0, 0x63, 0x71, 0x01, 0x0F, 0x0B, (uint8_t)ecu, (uint8_t)(uds.size() >> 8),
                            (uint8_t)uds.size()};
    std::vector<uint8_t> out(head, head + sizeof head);
    out.insert(out.end(), uds.begin(), uds.end());
    return out;
}

static void feed(Flight& f, unsigned op, unsigned src, const std::vector<uint8_t>& p, long long ms) {
    f.receive(op, src, target, p.data(), p.size(), ms);
}

static const uint8_t listBytes[] = {0x59, 0x02, 0xFF, 0x48, 0x0D, 0x22, 0x09};
static const uint8_t waitBytes[] = {0x7F, 0x19, 0x78};

static void answerEndsTheFlightOnce() {
    Flight f;
    Reply out;
    f.begin(0x12, 1000);
    assert(!f.poll(1500, out));
    feed(f, kReplyOp, target, reply(0x12, std::vector<uint8_t>(listBytes, listBytes + 7)), 1600);
    assert(f.poll(1600, out) && out.outcome == kList && out.faults.size() == 1);
    assert(!f.poll(1601, out));
}

static void deadlineGivesATimeout() {
    Flight f;
    Reply out;
    f.begin(0x12, 1000);
    assert(!f.poll(2999, out));
    assert(f.poll(3000, out) && out.outcome == kTimeout);
    assert(!f.poll(3001, out));
}

static void pendingExtendsToFiveSeconds() {
    Flight f;
    Reply out;
    f.begin(0x12, 1000);
    feed(f, kReplyOp, target, reply(0x12, std::vector<uint8_t>(waitBytes, waitBytes + 3)), 1500);
    assert(!f.poll(3000, out) && !f.poll(5999, out));
    assert(f.poll(6000, out) && out.outcome == kTimeout);
}

static void otherSendersUnitsAndOperationsAreIgnored() {
    Flight f;
    Reply out;
    const std::vector<uint8_t> list(listBytes, listBytes + 7);
    f.begin(0x12, 1000);
    feed(f, kReplyOp, target + 1, reply(0x12, list), 1100);
    feed(f, 0x3, target, reply(0x12, list), 1100);
    feed(f, kReplyOp, target, reply(0x18, list), 1100);
    f.receive(kReplyOp, target, target, NULL, 0, 1100);
    feed(f, kReplyOp, target, reply(0x12, list), 999);
    assert(!f.poll(1200, out));
    feed(f, kReplyOp, target, reply(0x12, list), 1200);
    assert(f.poll(1200, out) && out.outcome == kList);
}

static void aReplyWithoutARequestAndACancelledOneDoNothing() {
    Flight f;
    Reply out;
    const std::vector<uint8_t> list(listBytes, listBytes + 7);
    feed(f, kReplyOp, target, reply(0x12, list), 1000);
    assert(!f.poll(1000, out));
    f.begin(0x12, 1000);
    f.cancel();
    feed(f, kReplyOp, target, reply(0x12, list), 1100);
    assert(!f.poll(9000, out));
}

static void headUnitRefusalEndsTheFlight() {
    Flight f;
    Reply out;
    const uint8_t refuse[] = {0xF0, 0x63, 0x7F, 0x31, 0x22};
    f.begin(0x12, 1000);
    f.receive(kReplyOp, target, target, refuse, sizeof refuse, 1100);
    assert(f.poll(1100, out) && out.outcome == kHeadUnit && out.reason == 0x22);
}

int main() {
    answerEndsTheFlightOnce();
    deadlineGivesATimeout();
    pendingExtendsToFiveSeconds();
    otherSendersUnitsAndOperationsAreIgnored();
    aReplyWithoutARequestAndACancelledOneDoNothing();
    headUnitRefusalEndsTheFlight();
    puts("fault flight: ok");
    return 0;
}
