// SPDX-License-Identifier: GPL-3.0-only
// the monotonic clock in milliseconds, the one the page reads its record against
#ifndef APPS_FAULT_CODES_READER_CLOCK_HPP
#define APPS_FAULT_CODES_READER_CLOCK_HPP

#include <time.h>

namespace faults {

inline long long nowMs() {
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return (long long)t.tv_sec * 1000 + t.tv_nsec / 1000000;
}

}

#endif
