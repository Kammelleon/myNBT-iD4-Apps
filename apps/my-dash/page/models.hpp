// SPDX-License-Identifier: GPL-3.0-only
// digits, bars and marks as image ids
#ifndef APPS_MY_DASH_PAGE_MODELS_HPP
#define APPS_MY_DASH_PAGE_MODELS_HPP
#include "apps/my-dash/page/images.hpp"
#include "platform/sport-page/convert.hpp"
#include "platform/sport-page/images.hpp"

namespace dash {
inline int whole(double v) { return int(v < 0 ? v - 0.5 : v + 0.5); }
inline int clamp(int v, int low, int high) { return v < low ? low : v > high ? high : v; }

struct Models : sport_page::ImageSet<FIRST_MODEL, LAST_MODEL> {
    // right-aligned digits; cell `dot` is a wider image with the decimal point, 0 for a whole number
    void digits(unsigned model, unsigned base, unsigned dotted, unsigned cells, unsigned dot, int value, bool valid) {
        bool sign = valid && value < 0;
        unsigned n = !valid ? 0 : sign ? -value : value;
        for (unsigned i = 0; i < cells; ++i, n /= 10) {
            unsigned glyph = 11;
            if (!valid) glyph = i ? 11 : 10;
            else if (n || i <= dot) glyph = n % 10;
            else if (sign) {
                glyph = 10;
                sign = false;
            }
            at(model+i) = (dot && i == dot ? dotted : base) + glyph;
        }
    }

    // two decimals up to 2.99 with the first two digits in one cell, or a whole number up to 99
    void pressed(unsigned model, unsigned base, unsigned lead, int value, bool dot, bool valid) {
        value = clamp(value, 0, dot ? 299 : 99);
        at(model) = base + (valid ? value % 10 : 10);
        at(model+1) = lead + (valid ? value / 10 + (dot ? 0 : 30) : 30);
    }

    // degrees with their unit in one image
    void degrees(unsigned model, int celsius, bool valid, bool f) {
        const int low = f ? F_LOW : CABIN_LOW, high = f ? F_HIGH : CABIN_HIGH;
        const int value = f ? units::fahrenheit(celsius) : celsius;
        at(model) = (f ? CABINS_F : CABINS) + (valid ? clamp(value, low, high) : high + 1) - low;
    }

    // the rail: ones and tens in cells, thousands and hundreds together; a point after the tens' digit for kpsi
    void rail(unsigned model, unsigned base, unsigned point, unsigned lead, int value, bool valid) {
        at(model) = base + (valid ? value % 10 : 10);
        at(model+1) = !valid ? base + 11 : point ? point + value / 10 % 10 : base + (value > 9 ? value / 10 % 10 : 11);
        at(model+2) = lead + (valid ? value / 100 : 0);
    }

    void bar(unsigned model, unsigned base, unsigned segments, double part, bool valid) {
        at(model) = base + (valid ? clamp(whole(part * segments), 0, segments) : 0);
    }
    void marker(unsigned model, unsigned base, double part, bool valid, int steps = 50) {
        at(model) = base + (valid ? 1 + clamp(whole(part * steps), 0, steps) : 0);
    }

    // the bar and the colours go by Celsius, the number by the units shown
    void temperature(unsigned model, unsigned bars, int degrees, bool valid, int hot, bool f) {
        const unsigned base = !valid ? WHITE44 : degrees < 79 ? BLUE44 : degrees >= hot ? RED44 : WHITE44;
        const int shown = f ? units::fahrenheit(degrees) : degrees;
        digits(model, base, 0, 3, 0, shown, valid);
        at(model+3) = bars + (valid ? clamp((degrees - 40 + 4) / 5, 0, 24) : 0);
    }

    // on a bar of 0 to 90 degrees
    void chargeAir(unsigned model, int degrees, bool valid, bool f) {
        const bool red = valid && degrees >= AIR_HOT;
        const int shown = f ? units::fahrenheit(degrees) : degrees;
        digits(model, red ? RED44 : WHITE44, 0, 3, 0, shown, valid);
        bar(model+3, AIR_BAR, 24, degrees / 90.0, valid);
    }
};
}
#endif
