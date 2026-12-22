// SPDX-License-Identifier: GPL-3.0-only
// ring frames and iDrive text models for both page widths
#ifndef APPS_BOOST_AND_TORQUE_BASIC_HPP
#define APPS_BOOST_AND_TORQUE_BASIC_HPP
#include "apps/boost-and-torque/readings.hpp"
#include <stdio.h>
#include <string.h>

namespace page_values {
struct Display {
    Dial dials[dial_count];

    enum { images = 4, live = 6, count = 18, steps = 40 };
    struct Value {
        unsigned image;
        char text[16];
        bool operator!=(const Value& other) const {
            return image != other.image || strcmp(text, other.text) != 0;
        }
    };
    Value values[count];

    static unsigned level(int value, unsigned limit, unsigned count) {
        const int step = limit / count;
        if (value <= 0) return 0;
        return unsigned(value) >= limit ? count : (value + step / 2) / step;
    }

    static unsigned model(unsigned i) {
        static const unsigned models[] = {31, 33, 35, 36, 32, 34, 40, 41, 42, 43, 44, 45, 46, 47, 48, 49, 50, 51};
        return models[i];
    }

    const Value& value(unsigned i) const { return values[i]; }
    bool send(bmw::PluginApp& page, unsigned i) const {
        if (i < images) return page.updateModel(model(i), bmw::ImageID(values[i].image));
        return page.updateModel(model(i), values[i].text);
    }

    void render(const units::Choice& shown) {
        for (unsigned i = 0; i < dial_count; ++i) {
            values[i].image = 55000 + dials[i].lit;
            values[i+2].image = 55100 + dials[i].lit;
        }
        const int n = dials[boost].value;
        const int magnitude = n < 0 ? -n : n;
        const int scale = shown.psi ? 10 : 100;
        if (!dials[boost].valid) label(4, "--");
        else snprintf(values[4].text, sizeof values[4].text, shown.psi ? "%s%d.%d" : "%s%d.%02d",
                      n < 0 ? "-" : "", magnitude / scale, magnitude % scale);
        if (!dials[torque].valid) label(5, "--");
        else snprintf(values[5].text, sizeof values[5].text, "%d", dials[torque].value);
        label(6, shown.psi ? "Boost (psi)" : "Boost (bar)");
        label(7, shown.pound_feet ? "Torque (lb-ft)" : "Torque (Nm)");
        static const char* const pressure[][5] = {{"0", "0.5", "1", "1.5", "2"}, {"0", "7.3", "14.5", "21.8", "29"}};
        static const char* const moment[][5] = {{"0", "200", "400", "600", "800"}, {"0", "148", "295", "443", "590"}};
        for (unsigned i = 0; i < 5; ++i) {
            label(8+i, pressure[shown.psi][i]);
            label(13+i, moment[shown.pound_feet][i]);
        }
    }

    void label(unsigned i, const char* text) { snprintf(values[i].text, sizeof values[i].text, "%s", text); }
};
}
#endif
