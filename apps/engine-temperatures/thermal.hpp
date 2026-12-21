// SPDX-License-Identifier: GPL-3.0-only
// temperature units, warm-up time and gearbox trend
#ifndef APPS_ENGINE_TEMPERATURES_THERMAL_HPP
#define APPS_ENGINE_TEMPERATURES_THERMAL_HPP
#include "platform/sport-page/convert.hpp"
#include "platform/sport-page/images.hpp"

namespace sport_page {
template<unsigned last> struct Thermal : ImageSet<200, last> {
    enum { count = last - 199, coolant_hot = 118, oil_hot = 151, gearbox_hot = 121, air_hot = 65 };
    using ImageSet<200, last>::at;
    using ImageSet<200, last>::number;
    enum State { missing, warming, ready, hot };
    bool fahrenheit;

    explicit Thermal(bool f) : fahrenheit(f) {}

    // whole degrees in the shown unit; the thresholds and bars stay in Celsius
    int shown(int celsius) const { return fahrenheit ? units::fahrenheit(celsius) : celsius; }

    static State status(int degrees, bool valid, int red) {
        return !valid ? missing : degrees >= red ? hot : degrees >= 79 ? ready : warming;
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
};
}
#endif
