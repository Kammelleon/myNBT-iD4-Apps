// SPDX-License-Identifier: GPL-3.0-only
// lost, passing and interrupted readings of the temporary list, and its mark in the channels file
#include "platform/sport-reader/test_list_bench.hpp"
#include <algorithm>

// answers that do not come cost a quiet time, not the direct channel; three in a row end the lists
static void losses() {
    Bench b;
    const uint8_t late[] = {0xF0, 0x63, 0x71, 1, 0x0F, 0x0B, 0x12, 0, 4, 0x6C, 3, 0xF3, 3};
    const unsigned both = 1u << kBoost | 1u << kOil;
    for (unsigned i = 0; i < 3; ++i) {
        assert(b.session.queue(1, b.now) && b.session.begin(1, b.now));
        b.session.sent(true, b.now);
        b.now += kReplyMs;
        assert(b.session.take(b.out, b.now) && !strcmp(b.session.event().error, "timeout"));
        b.session.receive(late, sizeof late, b.now + 100);
        assert(b.session.status() == kOk && !b.session.queue(both, b.now + kPendingMs));
        b.now += kPendingMs + 1;
        assert(b.out.refused == (i == 2 ? 15u : 0u));
    }
    assert(b.turn(both) && b.out.raw[kOil] == 75 && b.turn(both) && b.engine.requests == 0);
}

// a gearbox that answers in between does not keep a silent list in rotation
static void lossesBesideDirect() {
    Bench b;
    const unsigned both = 1u << kBoost | 1u << kOil;
    unsigned lists = 0;
    for (unsigned i = 0; i < 10 && !b.out.refused; ++i) {
        assert(b.session.queue(both, b.now) && b.session.begin(both, b.now));
        const std::vector<uint8_t> q = b.session.request();
        b.session.sent(true, b.now);
        lists += q[6] == 0x12;
        if (q[6] == 0x18) b.receive(b.answer(q));
        else b.now += kReplyMs;
        assert(b.session.take(b.out, b.now));
        b.now += kPendingMs + 1;
    }
    assert(lists == 3 && b.out.refused == 15 && b.out.raw[kOil] == 75);
}

// a car that sleeps as a whole gives nothing up, and all of it is read once it wakes; returns the gearbox's turns
static unsigned sleeps(Bench& b, unsigned mask) {
    const uint8_t given_up[] = {0xF0, 0x63, 0x7F, 0x31, 0x25};
    unsigned gearbox = 0;
    for (unsigned i = 0; i < 12; ++i) {
        assert(b.session.queue(mask, b.now) && b.session.begin(mask, b.now));
        gearbox += b.session.request()[6] == 0x18;
        b.session.sent(true, b.now);
        b.session.receive(given_up, sizeof given_up, b.now);
        assert(b.session.take(b.out, b.now) && !b.out.refused);
        b.now += kPendingMs + 1;
    }
    for (unsigned i = 0; i < 3; ++i) assert(b.turn(mask));
    assert(!b.out.refused && b.out.raw[kBoost] == 6600);
    return gearbox;
}

static void lossesOfBoth() {
    Bench beside, between;
    assert(sleeps(beside, 1u << kBoost | 1u << kOil) == 6 && beside.out.raw[kOil] == 75);
    // the gearbox between two values of one list, as in Temperatures, has its turn too
    std::swap(loadedChannels()[kTarget], loadedChannels()[kOil]);
    listedChannels() = 29;
    assert(sleeps(between, 7) == 4 && between.out.raw[kTarget] == 75 && between.out.raw[kRail] == 39000);
    std::swap(loadedChannels()[kTarget], loadedChannels()[kOil]);
    listedChannels() = 15;
}

// a table of lists only: an engine that is switched on after a minute is read
static void asleep() {
    Bench b;
    const Channel oil = loadedChannels()[kOil];
    loadedChannels()[kOil] = Channel();
    for (unsigned i = 0; i < 9; ++i) {
        assert(b.session.queue(15, b.now) && b.session.begin(15, b.now));
        b.session.sent(true, b.now);
        b.now += kReplyMs;
        assert(b.session.take(b.out, b.now) && !b.out.refused);
        b.now += kPendingMs + 1;
    }
    assert(b.turn(15) && b.turn(15) && b.out.raw[kBoost] == 6600 && b.out.raw[kRail] == 39000);
    loadedChannels()[kOil] = oil;
}

// the head unit's own refusal and one that passes are lost turns
static void passing() {
    Bench b;
    const uint8_t hu[] = {0xF0, 0x63, 0x7F, 0x31, 0x31};
    const uint8_t busy[] = {0xF0, 0x63, 0x71, 1, 0x0F, 0x0B, 0x12, 0, 3, 0x7F, 0x2C, 0x21};
    assert(b.session.queue(3, b.now) && b.session.begin(3, b.now));
    b.session.sent(true, b.now);
    Session refused(b.session), asked(b.session);
    refused.receive(hu, sizeof hu, b.now);
    assert(refused.take(b.out, b.now) && refused.status() == kOk && !b.out.refused && refused.event().nrc == 0x31);
    b.receive(b.engine.answer(b.session.request()));
    assert(b.session.queued() && b.session.begin(3, b.now));
    b.session.sent(true, b.now);
    b.receive(std::vector<uint8_t>(busy, busy + sizeof busy));
    assert(b.session.take(b.out, b.now) && !b.out.refused && !strcmp(b.session.event().error, "list-nrc"));
    asked = b.session;
    b.now += kPendingMs + 1;
    // a busy unit has not cleared the list, so nothing is added to it
    assert(asked.queue(3, b.now) && asked.begin(3, b.now));
    asked.sent(true, b.now);
    asked.receive(busy, sizeof busy, b.now);
    assert(asked.take(b.out, b.now) && asked.event().step == 1 && !b.out.refused && !asked.queued());
}

// a page that goes away ends a list half way
static void interrupted() {
    Bench b;
    const uint8_t cleared[] = {0xF0, 0x63, 0x71, 1, 0x0F, 0x0B, 0x12, 0, 4, 0x6C, 3, 0xF3, 3};
    assert(b.session.queue(3, b.now) && b.session.begin(3, b.now));
    b.session.sent(true, b.now);
    b.session.receive(cleared, sizeof cleared, b.now);
    assert(!b.session.begin(0, b.now) && !b.session.queued() && b.session.status() == kOk &&
           !b.session.unanswered(b.now));
    assert(!b.session.queue(3, b.now + kGapMs) && b.session.queue(3, b.now + kGapMs + 1));
}

static void channelFile() {
    ChannelScale s[2];
    assert(parseChannels("12 4841 2 0.15259 1 0 0 list\n18 DA12 2 1 1 -48 1\n", s, 2));
    assert(s[0].listed && s[0].did == 0x4841 && !s[1].listed);
    assert(!parseChannels("12 4841 2 0.15259 1 0 0 plain\n-\n", s, 2));
    assert(!parseChannels("12 4841 2 0.15259 1 0 list\n-\n", s, 2));
    assert(!parseChannels("12 4841 2 0.15259 1 0 0 list 1\n-\n", s, 2));
    const char* text = "12 4841 2 1 1 0 0 list\n-\n12 4748 2 1 1 0 0 list\n-\n18 DA12 2 1 1 0 0\n";
    FILE* f = fopen("list-channels.tmp", "w");
    assert(f && fputs(text, f) >= 0 && !fclose(f));
    assert(loadTable("list-channels.tmp") && listedChannels() == 5 && validTable() && !remove("list-channels.tmp"));
    Bench b;
    assert(b.turn(21) && b.out.raw[kBoost] == 6600 && b.out.raw[kRail] == 39000);
}

int main() {
    listEngine();
    losses();
    lossesBesideDirect();
    lossesOfBoth();
    asleep();
    passing();
    interrupted();
    channelFile();
    puts("Sport reader list losses passed");
}
