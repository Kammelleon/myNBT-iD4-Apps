// SPDX-License-Identifier: GPL-3.0-only
// which cars are recognised, what blocks a change and which answers count
#include "apps/xdrive/switch/conditions.hpp"
#include <assert.h>
#include <stdio.h>
#include <string.h>

using namespace xdrive;
typedef std::vector<uint8_t> Bytes;

template<size_t size> static Answer good(const uint8_t (&bytes)[size], uint64_t at = 1000) {
    Answer a(answered); a.at_ms = at;
    a.uds.assign(bytes, bytes + size);
    return a;
}

static Findings idling(uint8_t function, uint8_t request) {
    const uint8_t f[] = {0x62, 0xDB, 0xE1, function}, r[] = {0x62, 0x40, 2, 9, 0xC4, request, 0x0F};
    const uint8_t s[] = {0x62, 0x40, 4, 2, 0}, p[] = {0x62, 0xDA, 0x27, 0, 1, 0, 0, 0, 0};
    const uint8_t n[] = {0x41, 0x0C, 0x0A, 0x6C}, v[] = {0x41, 0x0D, 0};
    Findings all;
    all.function = good(f); all.request = good(r);
    all.service = good(s); all.park = good(p);
    all.rpm = good(n); all.speed = good(v, 1300);
    return all;
}

static void is(const char* expected, bool on, const Findings& f, bool hybrid = false) {
    const char* found = obstacle(on, hybrid, f);
    if (expected ? !found || strcmp(found, expected) : found != NULL) {
        printf("expected %s, found %s\n", expected ? expected : "none", found ? found : "none");
        assert(false);
    }
}

static void cars() {
    assert(supported(0x0F1BD0, 0x0F1480, 0x0F14B0) && supported(0x0F1060, 0x0F1480, 0x0F1270));
    assert(supported(0x0F1BD0, 0x0F1480, 0x0F1F20) && plugIn(0x0F1F20) && !plugIn(0x0F14B0));
    assert(!supported(0x0F2100, 0x0F2180, 0x0F14B0) && !supported(0x0F1BD0, 0x0F2190, 0x0F14B0));
    assert(!supported(0x0F1BD0, 0x0F1480, 0x0F1870) && !supported(0, 0, 0));
    assert(drive(1, 0x20) == all_wheels && drive(0, 0xE8) == rear_wheels && drive(1, 0xE8) == unclear);
    assert(drive(0, 0x20) == unclear && drive(1, 0xE0) == standby && drive(0, 0x60) == fallback);
}

static void obstacles() {
    is(NULL, false, idling(1, 0x20));
    is("already", true, idling(1, 0x20));
    is(NULL, true, idling(0, 0xE8));
    is("already", false, idling(0, 0x28));
    is("disagree", false, idling(0, 0x20));
    is("disagree", true, idling(1, 0x60));
    is("transfer-case-busy", false, idling(1, 0x60));
    is(NULL, true, idling(0, 0x62));
    for (int on = 0; on < 2; ++on) {
        const Findings base = idling(!on, on ? 0x70 : 0x20);
        Findings f = base;
        f.speed.uds[2] = 1;
        is("moving", on, f);
        f.speed = Answer();
        is("speed-unknown", on, f);
        f = base;
        f.park.uds[8] = 3;
        is(NULL, on, f);
        for (unsigned i = 3; i < 9; ++i) {
            f.park.uds[i] ^= 2;
            is(i == 4 ? "not-in-park" : "selector-unknown", on, f);
            f.park.uds[i] ^= 2;
        }
        f = base;
        f.rpm.uds[2] = f.rpm.uds[3] = 0;
        is("engine-off", on, f);
        f.rpm.uds[2] = 0x20;
        is("engine-fast", on, f);
        f.rpm.uds.resize(3);
        is("engine-unknown", on, f);
        f = base;
        f.function.uds[3] = 2;
        is("function-unknown", on, f);
    }
}

static void serviceIs(const char* expected, uint8_t state, uint8_t flags) {
    Findings f = idling(1, 0x20);
    f.service.uds[3] = state;
    f.service.uds[4] = flags;
    is(expected, false, f);
}

// only Off needs the transfer case to be well
static void transferCase() {
    serviceIs(NULL, 2, 0x1F);
    serviceIs("transfer-case-wear", 3, 0);
    serviceIs("transfer-case-protected", 3, 0x20);
    for (unsigned flags = 0x20; flags < 0x100; flags += 0x10) serviceIs("transfer-case-protected", 2, uint8_t(flags));
    for (unsigned state = 4; state < 16; ++state) serviceIs("transfer-case-protected", uint8_t(state), 0);
    Findings f = idling(1, 0x20);
    f.service = Answer();
    is("transfer-case-unknown", false, f);
    f = idling(0, 0xE8);
    f.service = f.request = Answer();
    is(NULL, true, f);
}

static void hybridAndManual() {
    Findings f = idling(1, 0x20);
    f.rpm = Answer();
    is("ready-unknown", false, f, true);
    uint8_t ready[28] = {0x62, 0xDE, 0};
    ready[8] = 1;
    f.drive_ready = good(ready);
    is(NULL, false, f, true);
    f.drive_ready.uds[8] = 0;
    is("not-ready", false, f, true);
    // a manual car has no P to ask for
    f = idling(1, 0x20);
    f.manual = true;
    is(NULL, false, f);
    f.park = f.rpm = Answer();
    is("engine-unknown", false, f);
}

static void answers() {
    const Question q = Question::data(stability, 0xDBE1);
    const uint8_t yes[] = {0xF0, 0x63, 0x71, 1, 0x0F, 0x0B, 0x29, 0, 4, 0x62, 0xDB, 0xE1, 1};
    assert(decode(q, yes, sizeof yes).ok(4) && decode(q, yes, sizeof yes - 1).state == stray);
    assert(decode(Question::data(stability, 0xDBE2), yes, sizeof yes).state == stray);
    assert(decode(Question::data(transfer_case, 0xDBE1), yes, sizeof yes).state == stray);
    assert(decode(Question::set(stability, 0xDBE1, 1), yes, sizeof yes).state == stray);
    const uint8_t no[] = {0xF0, 0x63, 0x71, 1, 0x0F, 0x0B, 0x29, 0, 3, 0x7F, 0x2E, 0x22};
    const Answer refusal = decode(Question::set(stability, 0xDBE1, 0), no, sizeof no);
    assert(refusal.state == refused && refusal.code == 0x22 && decode(q, no, sizeof no).state == stray);
    const uint8_t later[] = {0xF0, 0x63, 0x7F, 0x31, 0x78}, busy[] = {0xF0, 0x63, 0x7F, 0x31, 0x21};
    assert(decode(q, later, 5).state == pending && decode(q, busy, 5).state == tunnel_refused);
    const uint8_t index[] = {0x62, 0xF1, 0x50, 0x0F, 0x1B, 0xD0}, wide[] = {0x62, 0xF1, 0x50, 0, 0x0F, 0x1B, 0xD0};
    const uint8_t longer[] = {0x62, 0xF1, 0x50, 0x0F, 0x1B, 0xD0, 7};
    assert(softwareIndex(good(index)) == 0x0F1BD0 && softwareIndex(good(wide)) == 0x0F1BD0 &&
           softwareIndex(good(longer)) == 0x0F1BD0 && !softwareIndex(Answer()));
    const nbt::most::Msg m = frame(Question::set(stability, 0xDBE1, 0), 0x1004);
    const uint8_t sent[] = {0x63, 0xF0, 0x31, 1, 0x0F, 0x0B, 0x29, 0, 4, 0x2E, 0xDB, 0xE1, 0};
    assert(m.data == Bytes(sent, sent + sizeof sent) && m.dst == 0x1004 && m.fblock == 6 && m.inst == 0xF0);
}

int main() {
    cars();
    obstacles();
    transferCase();
    hybridAndManual();
    answers();
    puts("recognised cars, conditions and answers passed");
}
