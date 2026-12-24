// SPDX-License-Identifier: GPL-3.0-only
// for the tests: a drive that reports to the regeneration logic every two seconds
#ifndef APPS_PARTICULATE_FILTER_FILTER_TEST_DRIVE_HPP
#define APPS_PARTICULATE_FILTER_FILTER_TEST_DRIVE_HPP
#include "apps/particulate-filter/filter/regeneration.hpp"
#include <assert.h>

using namespace particulate;

struct Drive {
    Regeneration r;
    uint64_t ms;
    unsigned metres;
    bool blind;  // no exhaust temperature

    explicit Drive(unsigned since) : ms(1000), metres(since), blind(false) {}

    void go(unsigned seconds, bool active, int exhaust, bool locked = false) {
        for (unsigned i = 0; i < seconds / 2; ++i) {
            ms += 2000;
            metres += 40;
            Report now(ms);
            now.active = active;
            now.locked = locked;
            now.exhaust_known = !blind;
            now.distance_known = true;
            now.exhaust_c = exhaust;
            now.distance_m = metres;
            r.feed(now);
        }
    }
};

#endif
