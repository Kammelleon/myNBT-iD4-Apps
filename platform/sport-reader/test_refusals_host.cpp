// SPDX-License-Identifier: GPL-3.0-only
// what a refusal of the control unit does: a final one ends its channel, busy and wrong conditions do not
#include "platform/sport-reader/session.hpp"
#include <assert.h>

namespace {
using namespace sport;
enum { kRpm, kSpeed };

void reply(Session& s, long long now_ms) {
    const unsigned id = channels[s.metric()].did;
    const uint8_t frame[] = {0xF0, 0x63, 0x71, 1, 0x0F, 0x0B, 0x12, 0, 5, 0x62, uint8_t(id >> 8), uint8_t(id), 0, 160};
    s.receive(frame, sizeof frame, now_ms);
}

void testRefusal() {
    const uint8_t hu[] = {0xF0, 0x63, 0x7F, 0x31, 0x31};
    uint8_t ecu[] = {0xF0, 0x63, 0x71, 1, 0x0F, 0x0B, 0x12, 0, 3, 0x7F, 0x22, 0x31};
    Session first;
    assert(first.queue(3, 1000) && first.begin(3, 1000) && first.event().id == 0x4807);
    first.sent(true, 1001);
    Session ambiguous(first);
    ambiguous.receive(hu, sizeof hu, 1010);
    assert(ambiguous.status() == kExchange);
    first.receive(ecu, sizeof ecu, 1010);
    Samples out;
    char text[recordBytes];
    assert(first.take(out, 1010) && first.status() == kOk && out.refused == 1);
    assert(out.format(text, sizeof text) > 0 && !strcmp(text, "S3 1 0 0 0 0 0 0 0 0\n"));
    assert(!first.queue(3, 1260) && first.queue(3, 1261) && first.begin(3, 1261));
    assert(first.event().id == 0x4AB1);
    first.sent(true, 1262);
    ecu[11] = 0x78;
    first.receive(ecu, sizeof ecu, 1300);
    reply(first, 4000);
    assert(first.take(out, 4001) && out.raw[kSpeed] == 160 && out.refused == 1);
    first.restrictTo(0);
    assert(!first.queue(1, 5000) && first.queue(3, 5100) && first.metric() == kSpeed);
}

// the other channel comes next, and this one has its turn again
void testPassing() {
    const uint8_t codes[] = {0x21, 0x22};
    for (unsigned i = 0; i < 2; ++i) {
        const uint8_t no[] = {0xF0, 0x63, 0x71, 1, 0x0F, 0x0B, 0x12, 0, 3, 0x7F, 0x22, codes[i]};
        Session s;
        Samples out;
        assert(s.queue(3, 1000) && s.begin(3, 1000) && s.event().id == 0x4807);
        s.sent(true, 1001);
        s.receive(no, sizeof no, 1010);
        assert(s.take(out, 1010) && s.status() == kOk && !out.refused && !out.time_ms[0]);
        assert(s.queue(3, 1261) && s.begin(3, 1261) && s.event().id == 0x4AB1);
        s.sent(true, 1262);
        reply(s, 1300);
        assert(s.take(out, 1301) && out.time_ms[kSpeed] && s.queue(3, 1552) && s.metric() == 0);
    }
}
// the head unit's own busy or "not now" answer is one lost turn of a direct read, not the end of the session
void testHeadUnitBusy(uint8_t code) {
    const uint8_t busy[] = {0xF0, 0x63, 0x7F, 0x31, code};
    Session s;
    Samples out;
    assert(s.queue(3, 1000) && s.begin(3, 1000));
    s.sent(true, 1001);
    s.receive(busy, sizeof busy, 1010);
    assert(s.take(out, 1010) && s.status() == kOk && !out.refused && !out.time_ms[0]);
    assert(!s.unanswered(1010) && !strcmp(s.event().error, "hu-nrc"));
    assert(s.queue(3, 1010 + kGapMs + 1) && s.metric() == kSpeed);
}
}

int main() {
    testRefusal();
    testPassing();
    testHeadUnitBusy(0x21);
    testHeadUnitBusy(0x22);
    puts("Sport reader refusal checks passed");
}
