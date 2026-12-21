// SPDX-License-Identifier: GPL-3.0-only
// parse RAM samples and select the dial models
#ifndef APPS_BOOST_AND_TORQUE_PAGE_DIAL_VALUES_HPP
#define APPS_BOOST_AND_TORQUE_PAGE_DIAL_VALUES_HPP

#include "apps/boost-and-torque/page/record_fields.hpp"
#include "platform/sport-page/convert.hpp"
#ifdef DESIGN_BARS
#include "apps/boost-and-torque/bars/bars.hpp"
#else
#include "apps/boost-and-torque/page/models.hpp"
#endif
#include <stdint.h>
#include <stdio.h>
#include <string.h>

namespace page_values {
struct Changes {
    bool images[Display::count];
};

const unsigned live_limit_ms = 2000;
const unsigned normal_period_ms = 150;
const unsigned ambient_limit_ms = 15000;

inline unsigned speed_period(const Line& line) {
    if (line.size == 2 && line.bytes[1] == '\n') {
        if (line.bytes[0] == '1') return 250;
        if (line.bytes[0] == '3') return 100;
    }
    return normal_period_ms;
}

inline int want_line(char* line, size_t size, uint64_t now_ms, unsigned period_ms) {
    return snprintf(line, size, "%llu %u\n", static_cast<unsigned long long>(now_ms), period_ms);
}

inline bool fresh(uint64_t now_ms, uint64_t sample_ms, unsigned limit_ms) {
    return sample_ms <= now_ms && now_ms - sample_ms <= limit_ms;
}

inline Dial boost_dial(const Line& line, uint64_t now_ms, bool psi = false) {
    Dial dial = Dial();
    Fields fields(line);
    uint64_t seq, live_ms, live, ambient_ms, ambient;
    fields.separator();
    if (fields.number(seq) && fields.separator() &&
        fields.number(live_ms) && fields.separator() && fields.number(live, UINT16_MAX) && fields.separator() &&
        fields.number(ambient_ms) && fields.separator() && fields.number(ambient, UINT16_MAX) && fields.complete() &&
        fresh(now_ms, live_ms, live_limit_ms) && fresh(now_ms, ambient_ms, ambient_limit_ms)) {
        const int boost_mbar = ((2 * int(live) - int(ambient)) * 10) / 256;
        const int magnitude_mbar = boost_mbar < 0 ? -boost_mbar : boost_mbar;
        const int hundredths_bar = (magnitude_mbar + 5) / 10;
        dial.valid = true;
        dial.lit = Display::level(boost_mbar, 2000, sport_page::dial::count);
        dial.value = psi ? units::scaled(boost_mbar, 145038, 1000000) :
                     boost_mbar < 0 ? -hundredths_bar : hundredths_bar;
    }
    return dial;
}

inline Dial torque_dial(const Line& line, uint64_t now_ms, bool pound_feet = false) {
    Dial dial = Dial();
    Fields fields(line);
    uint64_t seq, sample_ms;
    int torque_nm;
    fields.separator();
    if (fields.number(seq) && fields.separator() && fields.number(sample_ms) && fields.separator() &&
        fields.integer(torque_nm) && fields.complete() && fresh(now_ms, sample_ms, live_limit_ms) &&
        torque_nm >= -999 && torque_nm <= 2000) {  // the range the Sport pages accept; FFFF is no torque
        dial.valid = true;
        dial.lit = Display::level(torque_nm, 800, sport_page::dial::count);
        dial.value = pound_feet ? units::pound_feet(torque_nm) : torque_nm;
    }
    return dial;
}

inline Display select(const Line& boost_line, const Line& torque_line, uint64_t now_ms,
                      const units::Choice& shown = units::metric_units()) {
    Display display;
    display.dials[boost] = boost_dial(boost_line, now_ms, shown.psi);
    display.dials[torque] = torque_dial(torque_line, now_ms, shown.pound_feet);
    display.render(shown);
    return display;
}
}
#endif
