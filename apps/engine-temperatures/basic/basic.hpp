// SPDX-License-Identifier: GPL-3.0-only
// temperature digits, bar levels and warm-up indicators
#ifndef APPS_ENGINE_TEMPERATURES_BASIC_HPP
#define APPS_ENGINE_TEMPERATURES_BASIC_HPP
#include "apps/engine-temperatures/thermal.hpp"

namespace sport_page {
struct ThermalPanel : Thermal<235> {
    Sample baseline;
    uint64_t cold_ms;
    int warm_seconds, rate_tenths;

    explicit ThermalPanel(bool f) : Thermal<235>(f) { reset(); }

    void reset() {
        cold_ms = 0;
        warm_seconds = -1;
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

    void warmUp(State state, uint64_t now_ms) {
        if (state == missing) {
            cold_ms = 0;
            warm_seconds = -1;
        } else if (state == warming) {
            if (!cold_ms) cold_ms = now_ms;
            warm_seconds = -1;
        } else if (cold_ms) {
            warm_seconds = int((now_ms - cold_ms) / 1000);
            cold_ms = 0;
        }
    }

    State row(unsigned index, int degrees, bool valid, int red) {
        const unsigned model = 201 + index * 5;
        const State state = status(degrees, valid, red);
        number(model, 55001, 3, shown(degrees), valid);
        at(model+3) = 55037 + state;
        const unsigned lit = valid ? level(degrees-40, 120, 40) : 0;
        at(model+4) = 55045 + 41 * index + lit;
        at(232+index) = 55229 + 41 * index + lit;
        return state;
    }

    void clockDigits(int seconds) {
        number(221, 55199, 5, 0, false);
        if (seconds < 0 || seconds >= 6000) return;
        at(221) = 55199 + seconds % 10;
        at(222) = 55199 + seconds / 10 % 6;
        at(223) = 55211;
        at(224) = 55199 + seconds / 60 % 10;
        if (seconds >= 600) at(225) = 55199 + seconds / 600;
    }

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
        at(200) = fahrenheit ? 55352 : 55000;
        at(235) = fahrenheit ? 55353 : 55228;
        const State water = row(0, data.coolant, data.valid & SPORT_COOLANT, coolant_hot);
        const State oilState = row(1, data.oil, data.valid & SPORT_OIL, oil_hot);
        const State state = water == hot || oilState == hot ? hot : water < oilState ? water : oilState;
        warmUp(water < oilState ? water : oilState, now_ms);
        clockDigits(warm_seconds);
        at(220) = 55041 + state;
    }

    void diagnostics(const Sample& air, const Sample& gearbox) {
        row(2, gearbox.value, gearbox.stamp != 0, gearbox_hot);
        trend(gearbox.value < 79 ? rate_tenths : 1000);
        number(216, air.stamp && air.value >= air_hot ? 55025 : 55013, 3, shown(air.value), air.stamp != 0);
        at(219) = 55168 + (air.stamp ? level(air.value, 90, 30) : 0);
    }
};
}
#endif
