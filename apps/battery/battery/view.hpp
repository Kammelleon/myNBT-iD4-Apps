// SPDX-License-Identifier: GPL-3.0-only
// what every style of the page draws, in metric units
#ifndef APPS_BATTERY_BATTERY_VIEW_HPP
#define APPS_BATTERY_BATTERY_VIEW_HPP
#include "platform/sport-page/convert.hpp"
#include "platform/sport-page/units.hpp"

namespace battery {

struct Value {
    int number;
    bool valid;
};

struct View {
    enum State { nothing, unset, waiting, charging, supplying, steady, states };
    // the charge that is drawn in orange, a mark of the drawing and no limit of BMW's
    enum { low_percent = 50 };
    // the ends of the voltage bar, in tenths
    enum { volts_from = 110, volts_span = 50 };

    State state;
    // amps without a sign; volts, amps, celsius and wanted in tenths
    Value percent, volts, amps, celsius, alternator, wanted;
    Value drain;  // minutes at rest with more than 80 mA
    bool old;     // percent is the last one iDrive knew, drawn gray

    bool low() const { return percent.valid && percent.number < low_percent; }
    // hours from 100 minutes on
    bool hours() const { return drain.valid && drain.number >= 100; }
    Value drained() const {
        const Value v = {hours() ? (drain.number + 30) / 60 : drain.number, drain.valid};
        return v;
    }
    Value heat(bool fahrenheit) const {
        const int tenths = fahrenheit ? celsius.number * 9 / 5 + 320 : celsius.number;
        const Value v = {(tenths + (tenths < 0 ? -5 : 5)) / 10, celsius.valid};
        return v;
    }
};

}
#endif
