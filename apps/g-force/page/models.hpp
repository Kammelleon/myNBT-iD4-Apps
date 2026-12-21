// SPDX-License-Identifier: GPL-3.0-only
// map the signed axes, directional peaks and controls to installed images
#ifndef APPS_G_FORCE_PAGE_MODELS_HPP
#define APPS_G_FORCE_PAGE_MODELS_HPP
#include "apps/g-force/page/compass.hpp"
#include "platform/sport-page/images.hpp"
#include "platform/sport-page/samples.hpp"
#include "platform/sport-page/screen.hpp"
#include <stdlib.h>

namespace sport_page {
struct Inputs {
    Sample values[5];
    void set(unsigned i, int value, uint64_t ms) {
        values[i].stamp = ms;
        values[i].value = value;
    }
};

struct Peaks {
    int mg[4];  // left, right, acceleration, braking
};

struct Meter : ImageSet<200, 256> {
    void decimal(unsigned model, unsigned base, int mg, bool valid) {
        const unsigned digits = (abs(mg)+5)/10;
        at(model) = base + (valid ? 12 + digits/100 : 15);
        at(model+1) = base + (valid ? digits/10%10 : 10);
        at(model+2) = base + (valid ? digits%10 : 11);
    }

    void motion(const Sample& lateral, const Sample& forward) {
        decimal(229, 55606, lateral.value, lateral.stamp != 0);
        decimal(232, 55606, forward.value, forward.stamp != 0);
        const bool valid = lateral.stamp && forward.stamp;
        const int x = lateral.value, y = -forward.value;
        const bool neutral = abs(x) <= 20 && abs(y) <= 20;
        const int blade = valid && !neutral ? compass::direction(x, y) : -1;
        for (int i = 0; i < 6; ++i) at(202+i) = compass::arc(i, blade);
        compass::dot(&at(208), x, y, valid);
    }

    void draw(const Inputs& live, const Peaks& peaks, unsigned* ids) {
        at(200) = 55000;
        at(201) = 55001;
        motion(live.values[0], live.values[1]);
        for (unsigned i = 0; i < 4; ++i) {
            const int mg = peaks.mg[i];
            decimal(235+3*i, mg >= 1000 ? 55638 : 55622, mg, mg > 0);
        }
        const Sample& pedal = live.values[2];
        const Sample& wheel = live.values[3];
        const Sample& brake = live.values[4];
        number(247, 55654, 3, pedal.value, pedal.stamp != 0);
        at(253) = 55666 + level(pedal.stamp ? pedal.value : 0, 100, 30);
        const int angle = wheel.stamp ? wheel.value : 0;
        number(250, 55654, 3, (abs(angle)+500)/1000, wheel.stamp != 0);
        at(256) = 55731 + (angle < 0 ? 1 : angle > 0 ? 2 : 0);
        const int steps = level(abs(angle), 180000, 15);
        at(254) = 55712 + (angle < 0 ? -steps : steps);
        at(255) = 55728 + (brake.stamp ? brake.value+1 : 0);
        copy(*this, ids);
    }
};
}
#endif
