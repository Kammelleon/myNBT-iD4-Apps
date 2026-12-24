// SPDX-License-Identifier: GPL-3.0-only
// values that come only through the control unit's temporary list, next to one that is read directly
#include "platform/sport-reader/test_list_bench.hpp"

static void pairs() {
    Bench b;
    assert(b.turn() && b.engine.requests == 3 && b.engine.fills == 1);
    assert(b.out.raw[kBoost] == 6600 && b.out.raw[kTarget] == 11000 && !b.out.time_ms[kRail]);
    assert(b.out.time_ms[kBoost] == 1060 && b.out.time_ms[kTarget] == 1060 && b.session.event().elapsed_ms == 60);
    assert(b.turn() && b.out.raw[kRail] == 39000 && b.out.raw[kRailTarget] == 39300 && b.engine.list.size() == 2);
    assert(b.turn() && b.engine.requests == 6 && b.out.raw[kOil] == 75 && b.session.metric() == kBoost);
    b.engine.clears_empty = false;
    b.engine.list.clear();
    assert(b.turn() && b.out.raw[kBoost] == 6600 && !b.out.refused);
    // only one of the pair is wanted
    Bench one;
    assert(one.turn(1u << kTarget) && one.engine.list.size() == 1 && one.out.raw[kTarget] == 11000);
    assert(!one.out.time_ms[kBoost]);
}

static void refusals() {
    Bench b;
    b.engine.values.erase(0x42C8);
    assert(b.turn(3) && !b.out.refused && !b.out.time_ms[kBoost]);
    assert(b.turn(3) && b.out.raw[kBoost] == 6600 && !b.out.refused);
    assert(b.turn(3) && b.out.refused == 1u << kTarget && b.out.raw[kBoost] == 6600);
    assert(b.turn(3) && b.turn(3) && b.out.refused == 1u << kTarget);
    Bench small;
    small.engine.most = 1;
    for (unsigned i = 0; i < 7; ++i) assert(small.turn());
    assert(!small.out.refused);
    for (unsigned i = 0; i < channelCount; ++i) assert(small.out.time_ms[i]);
}

// an old list that stays, or another program's, makes the reply longer or shorter; it never becomes a value
static void foreignLists() {
    Bench b;
    b.session.queue(3, b.now);
    for (unsigned step = 0; step < 3; ++step) {
        assert(b.session.begin(3, b.now));
        const std::vector<uint8_t> q = b.session.request();
        if (step == 2) b.engine.list.pop_back();
        b.session.sent(true, b.now);
        b.receive(b.engine.answer(q));
    }
    assert(b.session.take(b.out, b.now) && b.session.status() == kOk && !b.out.time_ms[kBoost] && !b.out.refused);
    assert(!strcmp(b.session.event().error, "bad-reply") && b.session.event().step == 3);
    assert(b.session.idleMs(b.now) == kPendingMs + 1 && b.session.unanswered(b.now));
    b.now += kPendingMs + 1;
    assert(!b.session.unanswered(b.now));
    assert(b.turn(3) && b.out.raw[kBoost] == 6600);
}

// a list that was filled but cannot be read is split like one that cannot be filled
static void unreadable() {
    Bench b;
    const uint8_t no[] = {0xF0, 0x63, 0x71, 1, 0x0F, 0x0B, 0x12, 0, 3, 0x7F, 0x22, 0x31};
    assert(b.session.queue(3, b.now));
    for (unsigned step = 0; step < 3; ++step) {
        assert(b.session.begin(3, b.now));
        b.session.sent(true, b.now);
        if (step < 2) b.receive(b.engine.answer(b.session.request()));
    }
    b.receive(std::vector<uint8_t>(no, no + sizeof no));
    assert(b.session.take(b.out, b.now) && !b.out.refused && b.session.event().nrc == 0x31);
    b.now += kGapMs + 1;
    assert(b.turn(3) && b.engine.list.size() == 1 && b.out.raw[kBoost] == 6600 && !b.out.time_ms[kTarget]);
}

int main() {
    listEngine();
    pairs();
    refusals();
    foreignLists();
    unreadable();
    puts("Sport reader list checks passed");
}
