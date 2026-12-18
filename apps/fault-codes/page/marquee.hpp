// SPDX-License-Identifier: GPL-3.0-only
// the part of a long title that shows: it waits, moves a character at a time and waits at its end
#ifndef APPS_FAULT_CODES_PAGE_MARQUEE_HPP
#define APPS_FAULT_CODES_PAGE_MARQUEE_HPP
#include <stdint.h>

namespace fault_page {
enum { pause_ms = 2000, step_ms = 250 };

// the index of the first character in a window of the given width
inline unsigned marquee(unsigned length, unsigned width, uint64_t elapsed_ms) {
    if (length <= width) return 0;
    const unsigned travel = length - width;
    uint64_t at = elapsed_ms % (2 * pause_ms + travel * step_ms);
    if (at < pause_ms) return 0;
    at -= pause_ms;
    return at < travel * step_ms ? at / step_ms : travel;
}
}
#endif
