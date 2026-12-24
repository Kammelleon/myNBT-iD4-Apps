// SPDX-License-Identifier: GPL-3.0-only
// raw replies become readings, states and demand
#include "apps/particulate-filter/sample_channels.hpp"

using namespace particulate;

struct Bench {
    SampleScales table;
    Readings r;
    Round round;
    uint64_t ms;

    Bench() : ms(1000) {}
    void go(unsigned rounds, unsigned step_ms = 2000) {
        for (unsigned n = 0; n < rounds; ++n, ms += step_ms) {
            r.expire(ms);
            for (unsigned i = 0; i < channels; ++i) r.reply(i, table.scales[i], round.raw[i], ms);
        }
    }
};

static void reading() {
    Bench b;
    assert(b.r.view().state == View::waiting && !b.r.view().soot_dg.valid);
    b.go(2);
    const View v = b.r.view();
    assert(v.state == View::idle && !v.timed && !v.burning());
    assert(v.soot_dg.number == 184 && v.exhaust_c.number == 312 && v.drop_mbar.number == 24);
    assert(v.since_km.number == 286 && v.average_km.number == 416 && v.count.number == 187);
    const int gaps[] = {418, 372, 460, 398};
    for (unsigned i = 0; i < View::gaps; ++i) assert(v.gap_km[i].valid && v.gap_km[i].number == gaps[i]);
    // what a tester showed on a car: 40.13 g and 8.97 hPa
    b.r.reply(soot, b.table.scales[soot], 2630, b.ms);
    b.r.reply(drop, b.table.scales[drop], 22041, b.ms);
    assert(b.r.view().soot_dg.number == 401 && b.r.view().drop_mbar.number == 9);
    // ten seconds without an answer take the readings away, fifteen minutes the counters
    b.r.expire(b.ms + 10001);
    assert(b.r.view().state == View::waiting && !b.r.view().soot_dg.valid && b.r.view().count.valid);
    b.r.expire(b.ms + 900001);
    assert(!b.r.view().count.valid && !b.r.view().gap_km[0].valid);
}

static void regeneration() {
    Bench b;
    b.go(3);
    b.round.raw[mode] = word_running;
    b.round.raw[exhaust] = exhaust_raw(612);
    b.go(30);
    assert(b.r.view().burning() && b.r.view().whole && b.r.view().seconds == 58);
    // the counters are asked again as soon as it has succeeded
    assert(!(b.r.wanted(b.ms) >> average));
    b.round.raw[distance] = 0;
    b.go(1);
    b.r.expire(b.ms);
    b.r.reply(mode, b.table.scales[mode], word_idle, b.ms);
    b.r.reply(lock, b.table.scales[lock], 0, b.ms);
    assert(b.r.view().burning());
    b.r.reply(distance, b.table.scales[distance], 30, b.ms);
    b.r.reply(mode, b.table.scales[mode], word_idle, b.ms + 1000);
    b.r.reply(lock, b.table.scales[lock], 0, b.ms + 1000);
    assert(b.r.view().state == View::completed && b.r.view().timed);
    assert(b.r.wanted(b.ms + 1000) == (1u << channels) - 1 && !b.r.view().count.valid);
}

static void rejected() {
    Bench b;
    b.go(2);
    const unsigned none = 0xFFFFFFFFu;
    const unsigned bad[channels] = {none, 0xFF, 0xFFFF, 0xFFFF, 0, none, 0, 0xFFFF, 0, 0, 0, 0, none};
    for (unsigned i = 0; i < channels; ++i) assert(!b.r.reply(i, b.table.scales[i], bad[i], b.ms));
    const View v = b.r.view();
    assert(v.state == View::waiting && !v.soot_dg.valid && !v.exhaust_c.valid && !v.drop_mbar.valid);
    assert(!v.since_km.valid && !v.average_km.valid && !v.count.valid && !v.gap_km[0].valid && !v.gap_km[3].valid);
    // an engine that does not tell its state, and one that has never completed five regenerations
    Bench quiet;
    quiet.r.refuse(mode);
    quiet.r.reply(soot, quiet.table.scales[soot], soot_raw(20), 2000);
    assert(quiet.r.view().state == View::unknown && !(quiet.r.wanted(2000) & 1u));
    Bench young;
    young.round.raw[mark + 2] = young.round.raw[mark + 3] = young.round.raw[mark + 4] = 0;
    young.go(2);
    assert(young.r.view().gap_km[0].valid && !young.r.view().gap_km[1].valid && !young.r.view().gap_km[2].valid);
}

// an engine that never tells the exhaust temperature
static void blind() {
    Bench b;
    b.r.refuse(exhaust);
    b.r.reply(mode, b.table.scales[mode], word_idle, 1000);
    b.r.reply(lock, b.table.scales[lock], 0, 1000);
    assert(b.r.view().state == View::unknown);
    b.r.reply(mode, b.table.scales[mode], word_running, 3000);
    b.r.reply(lock, b.table.scales[lock], 0, 3000);
    assert(b.r.view().burning());
}

static void locked() {
    Bench b;
    b.round.raw[lock] = 1;
    b.go(2);
    assert(b.r.view().state == View::locked);
    // without the lock's answer the word alone is followed
    Bench alone;
    alone.r.refuse(lock);
    alone.r.reply(mode, alone.table.scales[mode], word_running, 5000);
    assert(alone.r.view().burning() && !alone.r.view().whole);
}

static void demand() {
    Bench b;
    assert(b.r.wanted(1000) == (1u << channels) - 1);
    b.go(1);
    assert(b.r.wanted(3000) == (1u << average) - 1);
    assert(b.r.wanted(61000) == (1u << mark) - 1);
    assert(b.r.wanted(301000) == (1u << channels) - 1);
}

int main() {
    reading();
    regeneration();
    rejected();
    blind();
    locked();
    demand();
    puts("Filter readings verified");
}
