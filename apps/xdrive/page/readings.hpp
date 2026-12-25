// SPDX-License-Identifier: GPL-3.0-only
// controller identity and the function and transfer case readings of one page visit
#ifndef APPS_XDRIVE_PAGE_READINGS_HPP
#define APPS_XDRIVE_PAGE_READINGS_HPP
#include "apps/xdrive/vehicle.hpp"
#include <stdint.h>

namespace xdrive {
enum Field { Dsc, Lmv, Egs, Function, Target, Count };
enum { identities = 7, signals = 24, lifetime_ms = 1800 };

struct Readings {
    unsigned value[Count], present, refused;
    uint64_t stamp[Count];
    bool engine_off;  // CDS says so

    Readings() : value(), present(0), refused(0), stamp(), engine_off(false) {}

    bool has(unsigned i) const { return (present & (1u << i)) != 0; }
    bool identified() const { return (present & identities) == identities; }
    bool unidentifiable() const { return (refused & identities) != 0; }
    unsigned index(unsigned i) const { return has(i) ? value[i] : 0; }
    bool ruledOut() const { return xdrive::ruledOut(index(Dsc), index(Lmv), index(Egs)); }
    bool supported() const { return identified() && xdrive::supported(value[Dsc], value[Lmv], value[Egs]); }

    // the transfer case can sleep until the engine runs; a plug-in hybrid drives without it
    bool asleep() const { return engine_off && !plugIn(index(Egs)); }

    // why the car cannot be switched, or not yet
    const char* obstacle(bool settled) const {
        if (ruledOut()) return "Not supported in this car.";
        if (!settled && !unidentifiable()) return "Still checking the car.";
        if (asleep()) return "Start the engine first.";
        switch (present & identities) {
            case 1u << Lmv | 1u << Egs: return "No answer: DSC.";
            case 1u << Dsc | 1u << Egs: return "No answer: transfer case.";
            case 1u << Dsc | 1u << Lmv: return "No answer: gearbox.";
            default: return "No answer from the car.";
        }
    }

    unsigned wanted() const {
        if (refused & identities) return 0;
        if (!identified()) return identities & ~present;
        return supported() ? signals & ~refused : 0;
    }

    void reject(unsigned i) {
        if (i >= Count) return;
        refused |= 1u << i;
        present &= ~(1u << i);
        if (i < Function) present &= identities;
    }

    void accept(unsigned i, unsigned raw, uint64_t ms) {
        // an index that comes together with another unit's refusal can still rule the car out
        const unsigned open = i < Function ? identities & ~(present | refused) : wanted();
        if (i >= Count || !ms || ms <= stamp[i] || !(open & (1u << i))) return;
        // a fourth byte after an index does not belong to it
        if (i < Function && raw > 0xFFFFFF) raw >>= 8;
        if (i < Function && !raw) return reject(i);
        value[i] = raw;
        stamp[i] = ms;
        present |= 1u << i;
    }

    void expire(uint64_t ms) {
        for (unsigned i = Function; i < Count; ++i)
            if (ms < stamp[i] || ms - stamp[i] > lifetime_ms) present &= ~(1u << i);
    }

    // LMV 4002: two bytes of torque, the qualifier of the request, the state of the unit that asks
    unsigned request() const { return (value[Target] >> 8) & 255; }
    unsigned source() const { return value[Target] & 255; }
    bool complete() const { return has(Function) && has(Target); }
    Drive drive() const { return complete() ? xdrive::drive(value[Function], request()) : unclear; }
};
}
#endif
