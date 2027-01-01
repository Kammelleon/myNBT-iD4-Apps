// SPDX-License-Identifier: GPL-3.0-only
// one iDrive value and the rolling fuel counter, as in Trip and Fuel
#ifndef APPS_TRIP_COST_PAGE_FUEL_HPP
#define APPS_TRIP_COST_PAGE_FUEL_HPP
#include "platform/sport-page/value.hpp"
#include <string.h>

namespace cost {
struct Value {
    uint64_t stamp;
    int value, unit;

    void read(const char* text, uint64_t ms, const char* key, const char* member, int low, int high, int step = 1000) {
        int64_t raw;
        stamp = 0;
        value = 0;
        if (!ms || !sport_page::cds::thousandths(text, key, member, raw)) return;
        if (raw < low * step || raw > high * step || raw % step) return;
        value = int(raw / step);
        stamp = ms;
    }

    // tenths in the unit set in iDrive: 1 l/100 km, 2 mpg UK, 3 mpg US, 4 km/l
    void consumption(const char* text, uint64_t ms) {
        const char* const key = "averageConsumption";
        Value given;
        given.read(text, ms, key, "unit", 1, 4);
        read(text, given.stamp, key, "averageConsumption2", 0, 999, 100);
        unit = stamp ? given.value : 0;
    }

    // litres per 100 km, or -1; a distance per litre of zero means that there is no average yet
    double economy() const {
        if (!stamp) return -1;
        if (unit == 1) return value / 10.0;
        const double litres = unit == 2 ? 282.481 : unit == 3 ? 235.215 : 100.0;
        return value ? litres * 10 / value : -1;
    }
};

struct Counter {
    // the step check allows the callback 300 ms of jitter; a step over max_step is a counter that went back
    enum { max_gap_ms = 1500, max_flow_lph = 150, jitter_ms = 300, max_step = 60000 };
    Value samples[6];
    unsigned count;

    void expire(uint64_t ms) {
        if (count && !recent(ms, samples[count-1].stamp, max_gap_ms + 1)) count = 0;
    }

    void push(const char* text, uint64_t ms) {
        Value sample;
        sample.unit = 0;
        sample.read(text, ms, "consumption", 0, 0, 65535);
        expire(ms);
        if (!sample.stamp) {
            count = 0;
            return;
        }
        if (count && ms == samples[count-1].stamp) --count;
        if (count) {
            const Value& last = samples[count-1];
            const unsigned delta = (sample.value - last.value) & 0xffff;
            const uint64_t gap_ms = ms - last.stamp;
            if (delta > max_step || delta * 36 > max_flow_lph * (gap_ms + jitter_ms) * 10) count = 0;
        }
        if (count == 6) {
            memmove(samples, samples+1, 5 * sizeof(Value));
            --count;
        }
        samples[count++] = sample;
    }

    // litres an hour over the window, or -1; Trip and Fuel assumes one microlitre per count
    double flow() const {
        if (count < 2) return -1;
        const double seconds = (samples[count-1].stamp - samples[0].stamp) / 1000.0;
        if (seconds < 2) return -1;
        unsigned delta = 0;
        for (unsigned i = 1; i < count; ++i)
            delta += (samples[i].value - samples[i-1].value) & 0xffff;
        return delta / seconds * 0.0036;
    }
};
}
#endif
