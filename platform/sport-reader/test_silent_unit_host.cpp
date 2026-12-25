// SPDX-License-Identifier: GPL-3.0-only
// a control unit that sleeps while the others answer: the reader goes on and has it as soon as it wakes up
#include "platform/sport-reader/once.hpp"
#include <assert.h>

const sport::Channel sport::channels[] = {
    {0x29, 0xF150, 0}, {0x19, 0xF150, 0}, {0x18, 0xF150, 0}, {0x29, 0xDBE1, 1}, {0x19, 0x4002, 4}
};
const unsigned sport::channelCount = sizeof channels / sizeof channels[0];

using namespace sport;

static const uint8_t given_up[] = {0xF0, 0x63, 0x7F, 0x31, 0x25}, wait_more[] = {0xF0, 0x63, 0x7F, 0x31, 0x78};

struct Car {
    Session session;
    Samples out;
    long long now;
    bool asleep;
    unsigned asked, missed;

    Car() : now(1000), asleep(false), asked(0), missed(0) {}

    void answer(uint8_t unit, const uint8_t* did) {
        const bool dsc = unit == 0x29;
        const uint8_t series = dsc ? 0x1B : 0x14;
        uint8_t frame[] = {0xF0, 0x63, 0x71, 1, 0x0F, 0x0B, unit, 0, 6, 0x62, did[0], did[1], 0x0F, series, 0x80, 0};
        if (did[0] == 0xDB) frame[8] = 4, frame[12] = 1;
        if (did[0] == 0x40) frame[8] = 7, frame[12] = 9, frame[13] = 0xC4, frame[14] = 0x20, frame[15] = 0x0F;
        session.receive(frame, 9 + frame[8], now);
    }

    // one question with its answer, or what the head unit says after it waited for one
    bool turn(unsigned mask) {
        if (!session.queue(mask, now)) return false;
        assert(session.begin(mask, now));
        const std::vector<uint8_t> q = session.request();
        session.sent(true, ++now);
        ++asked;
        const bool silent = asleep && q[6] == 0x19;
        if (silent) {
            session.receive(wait_more, sizeof wait_more, now + 50);
            now += 3050;
            session.receive(given_up, sizeof given_up, now);
            ++missed;
        } else {
            now += 80;
            answer(q[6], &q[10]);
        }
        assert(session.take(out, now) && session.status() == kOk && unitSilent(session.event()) == silent);
        assert(session.unanswered(now) == silent && !session.queue(mask, now + (silent ? kPendingMs : kGapMs)));
        now += (silent ? kPendingMs : kGapMs) + 1;
        return true;
    }
};

// the transfer case sleeps for minutes and answers once the engine runs, all to one reader
static void wakesUp() {
    Car car;
    car.asleep = true;
    for (unsigned i = 0; i < 3; ++i) assert(car.turn(7));
    assert(car.out.raw[0] == 0x0F1B80 && !car.out.time_ms[1] && car.out.raw[2] == 0x0F1480 && !car.out.refused);
    while (car.now < 300000) assert(car.turn(2));
    assert(car.missed > 30 && !car.out.time_ms[1]);
    car.asleep = false;
    assert(car.turn(2) && car.out.raw[1] == 0x0F1480);
    assert(car.turn(24) && car.turn(24) && car.out.raw[3] == 1 && car.out.raw[4] == 0x09C4200F);
    // an answer that is missed in between costs its turn alone
    car.asleep = true;
    assert(car.turn(24) && car.turn(24));
    car.asleep = false;
    assert(car.turn(24) && car.turn(24) && car.missed > 31 && !car.out.refused);
}

// an answer that comes after all means nothing until the next question is out, and then ends the reader
static void late() {
    Car car;
    car.asleep = true;
    assert(car.turn(2));
    const uint8_t did[] = {0xF1, 0x50};
    car.answer(0x19, did);
    assert(car.session.status() == kOk && !car.session.take(car.out, car.now) && !car.out.time_ms[1]);
    assert(car.session.queue(8, car.now) && car.session.begin(8, car.now));
    car.answer(0x19, did);
    assert(car.session.status() == kExchange);
}

static void logs() {
    Car car;
    Diagnostics log;
    FILE* f = fopen("silent-unit.tmp", "w+b");
    assert(f);
    const bool asleep[] = {false, true, true, true, false, false, true};
    for (unsigned i = 0; i < sizeof asleep; ++i) {
        car.asleep = asleep[i];
        assert(car.turn(2));
        log.log(f, car.session.event(), car.session.status());
    }
    rewind(f);
    char text[160];
    const char* const lines[] = {"diag reply ecu=19 did=F150", "status=lost ecu=19 did=F150 reason=hu-nrc nrc=25",
                                 "diag reply ecu=19 did=F150", "diag failed status=lost"};
    for (unsigned i = 0; i < 4; ++i) assert(fgets(text, sizeof text, f) && strstr(text, lines[i]));
    assert(!fgets(text, sizeof text, f) && !fclose(f) && !remove("silent-unit.tmp"));
}

int main() {
    wakesUp();
    late();
    logs();
    puts("Sport reader silent unit passed");
}
