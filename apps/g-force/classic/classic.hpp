// SPDX-License-Identifier: GPL-3.0-only
// the pull on a ring with the strongest one at each side of it, and both axes, pedal and wheel in rows
#ifndef APPS_G_FORCE_CLASSIC_CLASSIC_HPP
#define APPS_G_FORCE_CLASSIC_CLASSIC_HPP
#include "apps/g-force/classic/pull.hpp"
#include "apps/g-force/inputs.hpp"
#include "platform/sport-page/classic.hpp"

namespace sport_page {
struct Meter : ClassicSet<31, 59, 20> {
    enum Word { names, values = 4, row_units = 8, peak = 12, hot = 16 };  // peaks: left, right, top, bottom
    enum { points = 55121, lines = 55411 };

    static int hundredths(int mg) { return (abs(mg) + 5) / 10; }

    void motion(const Sample& lateral, const Sample& forward) {
        const bool valid = lateral.stamp && forward.stamp;
        const int x = lateral.value, y = -forward.value;
        const bool pulls = valid && (abs(x) > 20 || abs(y) > 20);
        for (unsigned i = 0; i < pull::arcs; ++i) at(32 + i) = 55001 + i * pull::arc_states + pull::arc(i, x, y, pulls);
        pull::point(&at(38), points, x, y, valid);
        fraction(values, hundredths(x), lateral.stamp != 0, 2);
        fraction(values + 1, hundredths(y), forward.stamp != 0, 2);
    }

    void draw(const Inputs& live, const Peaks& peaks) {
        static const char* const texts[] = {"Lateral", "Longitudinal", "Throttle", "Steering"};
        static const char* const row_unit[] = {"g", "g", "%", "\xB0"};  // iDrive takes Latin-1
        at(31) = 55000;
        at(59) = lines;
        motion(live.values[0], live.values[1]);
        const Sample& pedal = live.values[2];
        const Sample& wheel = live.values[3];
        whole(values + 2, pedal.value, pedal.stamp != 0);
        whole(values + 3, (abs(wheel.value) + 500) / 1000, wheel.stamp != 0);
        for (unsigned i = 0; i < 4; ++i) {
            // where the point goes: braking moves it up, accelerating down
            const int mg = peaks.mg[i < 2 ? i : 5 - i];
            word(names + i, texts[i]);
            word(row_units + i, row_unit[i]);
            fraction(peak + i, hundredths(mg), mg > 0, 2);
            fraction(hot + i, hundredths(mg), true, 2);
            word((mg >= 1000 ? peak : hot) + i, "");
        }
    }
};
}
#endif
