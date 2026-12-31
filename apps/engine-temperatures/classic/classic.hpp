// SPDX-License-Identifier: GPL-3.0-only
// three temperature gauges, charge air and the combined coolant and oil state
#ifndef APPS_ENGINE_TEMPERATURES_CLASSIC_HPP
#define APPS_ENGINE_TEMPERATURES_CLASSIC_HPP
#include "apps/engine-temperatures/thermal.hpp"
#include "platform/sport-page/classic.hpp"

namespace sport_page {
struct ThermalPanel : ClassicSet<31, manual_gearbox ? 58 : 57, manual_gearbox ? 30 : 33>, ThermalState {
    enum Word { scales, values = 15, units = 18, names = 21, air_name = 24, air_value,
                engine_name = manual_gearbox ? 24 : 26, state, warnings,
                fan_word = warnings + (manual_gearbox ? 3 : 4) };

    bool fahrenheit;
    explicit ThermalPanel(bool f) : fahrenheit(f) {}
    void reset() {}
    void revisit() {}
    void gearboxRate(const Sample&) {}
    // one word for name and value: the automatic page has no room for a second
    void fan(const Sample& percent, bool present) {
        word(fan_word, present ? "Fan" : "");
        if (present && percent.stamp) snprintf(texts[fan_word], word_size, "Fan %d %%", percent.value);
    }
    int shown(int celsius) const { return fahrenheit ? units::fahrenheit(celsius) : celsius; }

    void scale(unsigned i, const char* name, int celsius, bool valid, int red, int low, int step) {
        for (int j = 0; j < 5; ++j) whole(scales + 5*i + j, low + j*step, true);
        at(31 + i) = backdrops;
        const int offset = valid ? shown(celsius) - low : 0;
        gauge(34 + 8*i, backdrops + 1, level(offset, 4*step, dial::count), valid);
        word(names + i, name);
        degrees(values + i, warnings + i, units + i, celsius, valid, red, fahrenheit);
    }

    State row(unsigned i, const char* name, int celsius, bool valid, int red) {
        scale(i, name, celsius, valid, red, fahrenheit ? 100 : 40, fahrenheit ? 60 : 30);
        return status(celsius, valid, red, warmFrom(i));
    }

    void engine(const SportData& data, uint64_t) {
        const State water = row(0, "Coolant", data.coolant, data.valid & SPORT_COOLANT, coolant_hot);
        const State oil = row(1, "Engine oil", data.oil, data.valid & SPORT_OIL, oil_hot);
        static const char* const states[] = {"-", "Warming", "Ready", "Hot"};
        word(engine_name, "Engine");
        word(state, states[combined(water, oil)]);
        if (manual_gearbox) at(58) = 63533;  // the line above the engine
    }

    void diagnostics(const Sample& air, const Sample& gearbox) {
        const int low = fahrenheit ? 40 : 0, step = fahrenheit ? 40 : 25;
        if (manual_gearbox) return scale(2, "Charge air", air.value, air.stamp != 0, air_hot, low, step);
        row(2, "Gearbox", gearbox.value, gearbox.stamp != 0, gearbox_hot);
        word(air_name, "Charge air");
        const bool high = air.stamp && air.value >= air_hot;
        word(high ? air_value : warnings + 3, "");
        const unsigned index = high ? warnings + 3 : air_value;
        whole(index, shown(air.value), air.stamp != 0);
        const size_t n = strlen(texts[index]);
        snprintf(texts[index] + n, word_size - n, " %s", fahrenheit ? "\xB0" "F" : "\xB0" "C");
    }
};
}
#endif
