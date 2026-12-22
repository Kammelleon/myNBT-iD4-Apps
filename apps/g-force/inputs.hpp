// SPDX-License-Identifier: GPL-3.0-only
// signed motion, controls and directional peaks shared by the G-Force styles
#ifndef APPS_G_FORCE_INPUTS_HPP
#define APPS_G_FORCE_INPUTS_HPP
#include "platform/sport-page/samples.hpp"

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
}
#endif
