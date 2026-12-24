// SPDX-License-Identifier: GPL-3.0-only
// a reader session against a pretend control unit whose engine values come only through the temporary list
#ifndef PLATFORM_SPORT_READER_TEST_LIST_BENCH_HPP
#define PLATFORM_SPORT_READER_TEST_LIST_BENCH_HPP

#include "platform/fake-engine/fake-engine.hpp"
#include "platform/sport-channels/sport-channels.hpp"
#include "platform/sport-reader/session.hpp"
#include <assert.h>

const sport::Channel sport::channels[] = {
    {0x12, 0x4841, 2}, {0x12, 0x42C8, 2}, {0x12, 0x4748, 2}, {0x12, 0x4715, 2}, {0x18, 0xDA12, 2}
};
const unsigned sport::channelCount = sizeof channels / sizeof channels[0];

using namespace sport;
enum { kBoost, kTarget, kRail, kRailTarget, kOil, kAll = 31 };

struct Bench {
    Session session;
    Samples out;
    fake_engine::Engine engine;
    long long now;

    Bench() : now(1000) {
        engine.word(0x4841, 6600);
        engine.word(0x42C8, 11000);
        engine.word(0x4748, 39000);
        engine.word(0x4715, 39300);
    }

    std::vector<uint8_t> answer(const std::vector<uint8_t>& q) {
        if (q[6] == 0x12) return engine.answer(q);
        const uint8_t oil[] = {0xF0, 0x63, 0x71, 1, 0x0F, 0x0B, 0x18, 0, 5, 0x62, 0xDA, 0x12, 0, 75};
        return std::vector<uint8_t>(oil, oil + sizeof oil);
    }

    void receive(const std::vector<uint8_t>& frame) { session.receive(&frame[0], frame.size(), now); }

    // sends what is due and answers it, a list step by step; false when nothing is due
    bool turn(unsigned mask = kAll) {
        if (!session.queue(mask, now)) return false;
        while (session.begin(mask, now)) {
            const std::vector<uint8_t> q = session.request();
            now += 20;
            session.sent(true, now);
            receive(answer(q));
        }
        assert(session.status() == kOk);
        const bool news = session.take(out, now);
        now += kGapMs + 1;
        return news;
    }
};

inline void listEngine() {
    const Channel* c = channels;
    for (unsigned i = 0; i < channelCount; ++i) loadedChannels()[i] = c[i];
    listedChannels() = 15;
    channelsLoaded() = true;
}

#endif
