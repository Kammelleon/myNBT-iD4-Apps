// SPDX-License-Identifier: GPL-3.0-only
// what the page draws, in metric units
#ifndef APPS_OIL_PRESSURE_OIL_VIEW_HPP
#define APPS_OIL_PRESSURE_OIL_VIEW_HPP

namespace oil {
struct Value {
    int number;
    bool valid;
};

struct View {
    enum State { nothing, unset, waiting, off, running, states };
    State state;
    // hundredths of a bar above the air around; the lowest and highest since the page was opened, with a running engine
    Value now, lowest, highest;
    // what the engine asks for, on the same scale
    Value aim;
    Value celsius, rpm;
};
}
#endif
