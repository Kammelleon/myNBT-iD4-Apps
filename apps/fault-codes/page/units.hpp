// SPDX-License-Identifier: GPL-3.0-only
// the control units the page names, in the order of their name images
#ifndef APPS_FAULT_CODES_PAGE_UNITS_HPP
#define APPS_FAULT_CODES_PAGE_UNITS_HPP

namespace fault_page {
struct Unit {
    unsigned ecu;
    const char* name;
};

static const Unit units[] = {{0x12, "DME"}, {0x18, "EGS"}, {0x29, "DSC"}};

enum { unit_count = sizeof units / sizeof units[0], unit_unknown = unit_count, unit_blank = unit_count + 1 };

// the index of a unit's name image; an address with no name shows "ECU"
inline unsigned unit_name(unsigned ecu) {
    for (unsigned i = 0; i < unit_count; ++i)
        if (units[i].ecu == ecu) return i;
    return unit_unknown;
}
}
#endif
