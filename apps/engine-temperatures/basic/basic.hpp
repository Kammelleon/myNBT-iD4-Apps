// SPDX-License-Identifier: GPL-3.0-only
// temperature digits, bar levels, warm-up indicators and the fan
#ifndef APPS_ENGINE_TEMPERATURES_BASIC_HPP
#define APPS_ENGINE_TEMPERATURES_BASIC_HPP
#include "apps/engine-temperatures/thermal.hpp"

namespace sport_page {
// a manual car has neither the small charge air bar nor the oil trend
enum { engine_state = manual_gearbox ? 216 : 220, clock_model, split_bars = manual_gearbox ? 222 : 232,
       split_page = split_bars + 3, fan_model, fan_label = fan_model + 3 };

struct ThermalPanel : Thermal<fan_label> {
    enum { pair_grace_ms = 10000, visit_grace_ms = 90000, result_lifetime_ms = 2400000, restart_drop_c = 10 };
    Sample baseline;
    uint64_t cold_ms, ready_ms, absent_ms, last_pair_ms;
    int last_water_c, last_oil_c, rate_tenths;
    bool running, returning;

    explicit ThermalPanel(bool f) : Thermal<fan_label>(f) { reset(); }

    void reset() {
        cold_ms = ready_ms = absent_ms = last_pair_ms = 0;
        last_water_c = last_oil_c = 0;
        running = returning = false;
        gearboxRate(Sample());
    }

    void revisit() {
        returning = true;
        gearboxRate(Sample());
    }

    void gearboxRate(const Sample& current) {
        if (!current.stamp || !baseline.stamp) {
            baseline = current;
            rate_tenths = 1000;
            return;
        }
        const uint64_t elapsed_ms = current.stamp - baseline.stamp;
        if (elapsed_ms < 30000) return;
        const int change = (current.value - baseline.value) * 600000;
        const int half = int(elapsed_ms / 2);
        rate_tenths = (change + (change < 0 ? -half : half)) / int(elapsed_ms);
        baseline = current;
    }

    void warmUp(State state, const SportData& data, uint64_t now_ms) {
        // a page-absence is governed by the visit grace, not the shorter missing-pair grace
        const bool lost = absent_ms && !returning && now_ms - absent_ms >= pair_grace_ms;
        const bool away = returning && now_ms - last_pair_ms > visit_grace_ms;
        const bool cooled = state != missing && (returning || absent_ms) &&
            (last_water_c - data.coolant >= restart_drop_c || last_oil_c - data.oil >= restart_drop_c);
        if (lost || away || cooled || (ready_ms && now_ms - ready_ms >= result_lifetime_ms)) {
            running = false;
            ready_ms = 0;
        }
        if (state == missing) {
            if (!absent_ms) absent_ms = now_ms;
            return;
        }
        returning = false;
        absent_ms = 0;
        last_pair_ms = now_ms;
        last_water_c = data.coolant;
        last_oil_c = data.oil;
        if (state == warming) {
            if (!running) cold_ms = now_ms;
            running = true;
            ready_ms = 0;
        } else if (running) {
            running = false;
            ready_ms = now_ms;
        }
    }

    int64_t warmElapsed(uint64_t now_ms) const {
        if (!running && !ready_ms) return -1;
        const int64_t seconds = ((ready_ms ? ready_ms : now_ms) - cold_ms) / 1000;
        return absent_ms && !seconds ? -1 : seconds;
    }

    void bar(unsigned index, State word, int degrees, bool valid, int low, int span) {
        const unsigned model = 201 + index * 5;
        number(model, 55001, 3, shown(degrees), valid);
        at(model+3) = 55037 + word;
        const unsigned lit = valid ? level(degrees-low, span, 40) : 0;
        at(model+4) = 55045 + 41 * index + lit;
        at(split_bars+index) = 55229 + 41 * index + lit;
    }

    State row(unsigned index, int degrees, bool valid, int red) {
        const State state = status(degrees, valid, red, warmFrom(index));
        bar(index, state, degrees, valid, 40, 120);
        return state;
    }

    void clockDigits(int64_t seconds) {
        number(clock_model, 55199, 5, 0, false);
        if (seconds < 0 || seconds >= 6000) return;
        at(clock_model) = 55199 + seconds % 10;
        at(clock_model+1) = 55199 + seconds / 10 % 6;
        at(clock_model+2) = 55211;
        at(clock_model+3) = 55199 + seconds / 60 % 10;
        if (seconds >= 600) at(clock_model+4) = 55199 + seconds / 600;
    }

    void fan(const Sample& percent, bool present) { fanReading(fan_model, 55199, 55355, percent, present); }

    void trend(int celsius_tenths) {
        const int tenths = fahrenheit && celsius_tenths != 1000 ? units::fahrenheit_change(celsius_tenths)
                                                                : celsius_tenths;
        const bool show = tenths >= -999 && tenths <= 999;
        const unsigned magnitude = tenths < 0 ? -tenths : tenths;
        for (unsigned i = 226; i <= 230; ++i) at(i) = 55223;
        at(231) = !show ? 55227 : fahrenheit ? 55354 : 55226;
        if (!show) return;
        if (magnitude >= 100) at(227) = 55212 + magnitude / 100;
        at(magnitude >= 100 ? 226 : 227) = tenths < 0 ? 55222 : 55224;
        at(228) = 55212 + magnitude / 10 % 10;
        at(229) = 55225;
        at(230) = 55212 + magnitude % 10;
    }

    // warm-up ends when both readings are past warming, even while one of them is too hot
    void engine(const SportData& data, uint64_t now_ms) {
        at(200) = manual_gearbox ? backdrops + fahrenheit : fahrenheit ? 55352 : 55000;
        at(split_page) = manual_gearbox ? backdrops + 2 + fahrenheit : fahrenheit ? 55353 : 55228;
        const State water = row(0, data.coolant, data.valid & SPORT_COOLANT, coolant_hot);
        const State oilState = row(1, data.oil, data.valid & SPORT_OIL, oil_hot);
        warmUp(water < oilState ? water : oilState, data, now_ms);
        clockDigits(returning || (water == missing && oilState == missing) ? -1 : warmElapsed(now_ms));
        at(engine_state) = 55041 + combined(water, oilState);
    }

    void diagnostics(const Sample& air, const Sample& gearbox) {
        const bool red = air.stamp && air.value >= air_hot;
        if (manual_gearbox) return bar(2, red ? hot : missing, air.value, air.stamp != 0, 0, 90);
        row(2, gearbox.value, gearbox.stamp != 0, gearbox_hot);
        trend(gearbox.value < 79 ? rate_tenths : 1000);
        number(216, red ? 55025 : 55013, 3, shown(air.value), air.stamp != 0);
        at(219) = 55168 + (air.stamp ? level(air.value, 90, 30) : 0);
    }
};
}
#endif
