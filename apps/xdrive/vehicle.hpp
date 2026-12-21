// SPDX-License-Identifier: GPL-3.0-only
// the control units xDrive can be switched with, and what DSC and the transfer case say about the drive
#ifndef APPS_XDRIVE_VEHICLE_HPP
#define APPS_XDRIVE_VEHICLE_HPP
#include <stddef.h>

namespace xdrive {
template<size_t size> bool listed(const unsigned (&units)[size], unsigned index) {
    for (size_t i = 0; i < size; ++i)
        if (units[i] == index) return true;
    return false;
}

// DID F150 names the table BMW describes a unit with. Each of these has the same definition of what is used here:
// DBE1 in DSC_01, DSC_20, DSC_25, DSC_10 and DSC_I1, 4002 and 4004 in LMV_01, DA27 in the five gearbox tables.
inline bool fits(unsigned dsc, unsigned lmv, unsigned egs, bool unread) {
    static const unsigned brakes[] = {0x0F1060, 0x0F1620, 0x0F1860, 0x0F18F0, 0x0F1970, 0x0F1BD0, 0x0F1C50,
                                      0x0F1CE0, 0x0F1F30};
    static const unsigned gearboxes[] = {0x0F1270, 0x0F14B0, 0x0F14B8, 0x0F1890, 0x0F1F20};
    return ((unread && !dsc) || listed(brakes, dsc)) && ((unread && !lmv) || lmv == 0x0F1480) &&
           ((unread && !egs) || listed(gearboxes, egs));
}
inline bool supported(unsigned dsc, unsigned lmv, unsigned egs) { return fits(dsc, lmv, egs, false); }
// one unit is enough to rule a car out; zero stands for a unit that has not answered
inline bool ruledOut(unsigned dsc, unsigned lmv, unsigned egs) { return !fits(dsc, lmv, egs, true); }

// a plug-in hybrid's gearbox: the car can be ready to drive with its engine off, which EME_F18 reports in DE00
inline bool plugIn(unsigned egs) { return egs == 0x0F1F20; }
enum { plug_in_eme = 0x0F1DE0 };

enum Drive { unclear, all_wheels, rear_wheels, standby, fallback };

// function: DSC DBE1; request: the qualifier of the torque request in LMV 4002, names in LMV_01's
// TAB_LMV_SOLLWERTQUALIFIER. E8 is missing there; the transfer case reports it with the function off.
inline Drive drive(unsigned function, unsigned request) {
    if (function == 1 && request == 0x20) return all_wheels;
    if (function == 0 && (request == 0x28 || request == 0x70 || request == 0xE8)) return rear_wheels;
    if (request == 0xE0) return standby;
    if (request >= 0x60 && request <= 0x62) return fallback;
    return unclear;
}
}
#endif
