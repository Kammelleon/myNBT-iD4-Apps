// SPDX-License-Identifier: GPL-3.0-only
// exercise warm-up trends and timer with synthetic CDS sequences
#include "apps/engine-temperatures/page/warmup.hpp"
#include <assert.h>

using namespace temperatures;

static void record(Warmup& warmup, uint64_t now_ms, int coolant, int oil) {
    Readings readings;
    readings.coolant = coolant;
    readings.oil = oil;
    warmup.record(readings, now_ms);
}

static void coldStartAndWarming() {
    Warmup warmup;
    assert(warmup.view(1000).coolant.state == unavailable);
    assert(warmup.view(1000).timer == hidden);
    record(warmup, 1000, 40, 35);
    assert(warmup.view(1000).coolant.state == cold);
    assert(warmup.view(1000).oil.eta_min == no_eta);
    assert(warmup.view(1000).timer == hidden);
    for (int i = 0; i <= 5; ++i) {
        const uint64_t now_ms = 16000 + i * 12000;
        warmup.engine(750, now_ms);
        record(warmup, now_ms, 55 + i, 50 + i);
        if (i < 5) assert(warmup.view(now_ms).coolant.trend_tenths_per_min == 0);
    }
    const WarmupView view = warmup.view(76000);
    assert(view.coolant.state == warming && view.oil.state == warming);
    assert(view.coolant.trend_tenths_per_min == 50 && view.oil.trend_tenths_per_min == 50);
    assert(view.coolant.eta_min == 6 && view.oil.eta_min == 6);
    assert(view.timer == running && view.elapsed_s == 60);
    record(warmup, 76100, 89, 84);
    assert(warmup.view(76100).coolant.eta_min == under_minute);
}

static void historyAndGaps() {
    Warmup warmup;
    for (unsigned i = 1; i <= 242; ++i)
        record(warmup, i * 1000, i < 122 ? int(i / 2) : 84, i < 122 ? 100 : 100 - int((i - 122) / 5));
    const WarmupView view = warmup.view(242000);
    assert(view.coolant.state == warming && view.coolant.trend_tenths_per_min == 0);
    assert(view.coolant.eta_min == no_eta);
    assert(view.oil.state == cold && view.oil.trend_tenths_per_min < 0 && view.oil.eta_min == no_eta);
    record(warmup, 243000, missing, 76);
    assert(warmup.view(243000).coolant.state == unavailable);
    assert(warmup.view(243000).oil.trend_tenths_per_min < 0);
    assert(warmup.view(258000).oil.state == unavailable);
    assert(warmup.view(258000).oil.trend_tenths_per_min == 0);
    record(warmup, 259000, 84, 76);
    assert(warmup.view(259000).oil.trend_tenths_per_min == 0);
}

static void fitAndEtaLimits() {
    Trend sparse;
    for (unsigned i = 0; i < 5; ++i) sparse.record(80 + i, 1000 + i * 10000);
    assert(sparse.row(84, 90, 41000).trend_tenths_per_min == 0);
    sparse.record(85, 51000);
    assert(sparse.row(85, 90, 51000).trend_tenths_per_min == 0);
    sparse.record(86, 61000);
    assert(sparse.row(86, 90, 61000).trend_tenths_per_min == 60);

    Trend uneven;
    for (unsigned i = 0; i <= 5; ++i) uneven.record(80 + i + (i == 5), 1000 + i * 12000);
    assert(uneven.row(86, 90, 61000).trend_tenths_per_min == 57);

    Trend small;
    for (unsigned i = 0; i <= 120; ++i) small.record(i == 120 ? 71 : 70, 1000 + i * 1000);
    assert(small.row(71, 90, 121000).trend_tenths_per_min == 0);
    Trend slow;
    for (unsigned i = 0; i <= 5; ++i) slow.record(10 + i, 1000 + i * 12000);
    assert(slow.row(15, 165, 61000).eta_min == 30);
    assert(slow.row(15, 166, 61000).eta_min == no_eta);
}

static void engineSession() {
    Warmup warmup;
    warmup.engine(0, 1000);
    warmup.engine(missing, 2000);
    record(warmup, 2000, coolant_target_c, oil_target_c);
    assert(warmup.view(2000).timer == hidden);
    record(warmup, 3000, 50, 45);
    warmup.engine(750, 3000);
    assert(warmup.view(7000).elapsed_s == 4);
    assert(warmup.view(18000).timer == hidden);
    warmup.engine(0, 19000);
    record(warmup, 19000, coolant_target_c, oil_target_c);
    assert(warmup.view(19000).timer == hidden);
    warmup.engine(800, 34000);
    assert(warmup.view(34000).timer == running);
    assert(warmup.view(34000).elapsed_s == 31);
    record(warmup, 36000, coolant_target_c, oil_target_c - 1);
    assert(warmup.view(36000).timer == running);
    record(warmup, 38000, coolant_target_c, oil_target_c);
    const WarmupView view = warmup.view(38000);
    assert(view.coolant.state == ready && view.oil.state == ready);
    assert(view.timer == warm_after && view.elapsed_s == 35);
    warmup.engine(0, 40000);
    record(warmup, 41000, 50, 45);
    assert(warmup.view(60000).timer == warm_after && warmup.view(60000).elapsed_s == 35);
    warmup.engine(750, 65000);
    assert(warmup.view(66000).elapsed_s == 35);
}

int main() {
    coldStartAndWarming();
    historyAndGaps();
    fitAndEtaLimits();
    engineSession();
}
