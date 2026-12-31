// SPDX-License-Identifier: GPL-3.0-only
// controller identity and the function and transfer case readings of one page visit
#ifndef APPS_XDRIVE_PAGE_READINGS_HPP
#define APPS_XDRIVE_PAGE_READINGS_HPP
#include "apps/xdrive/vehicle.hpp"
#include <stdint.h>

namespace xdrive {
enum Field { Dsc, Lmv, Egs, Function, Target, Count };
enum { identities = 7, signals = 24, lifetime_ms = 1800 };
enum Brake { brake_unknown, brake_released, brake_set };

struct Readings {
    unsigned value[Count], present, refused;
    uint64_t stamp[Count];
    bool engine_off, manual;  // CDS says so
    Brake brake;
    bool gearless, asks_gearbox;  // DSC and the transfer case answered, the gearbox did not in its time
    uint64_t known_ms;            // when the gearbox was the last one left

    Readings() : value(), present(0), refused(0), stamp(), engine_off(false), manual(false), brake(brake_unknown),
                 gearless(false), asks_gearbox(false), known_ms(0) {}

    bool has(unsigned i) const { return (present & (1u << i)) != 0; }
    // the units that have to name themselves; a manual gearbox has none
    unsigned units() const { return manual ? identities & ~(1u << Egs) : unsigned(identities); }
    bool identified() const { return !(units() & ~present); }
    bool unidentifiable() const { return (refused & units()) != 0; }
    unsigned index(unsigned i) const { return has(i) ? value[i] : 0; }
    bool ruledOut() const { return xdrive::ruledOut(index(Dsc), index(Lmv), index(Egs)); }
    bool supported() const {
        return identified() && (manual ? !ruledOut() : xdrive::supported(value[Dsc], value[Lmv], value[Egs]));
    }

    // The drive can be shown without a gearbox, and only shown: a change needs its P. A question to a silent unit costs
    // the drive eight seconds, so after the first one it is repeated only now and then.
    void settle(uint64_t now) {
        enum { patience_ms = 4000, again_ms = 34000, turn_ms = 1200 };
        const bool alone = has(Dsc) && has(Lmv) && !has(Egs) && !ruledOut();
        if (!alone || !known_ms) known_ms = alone ? now : 0;
        const uint64_t waited = known_ms ? now - known_ms : 0;
        gearless = waited >= patience_ms;
        asks_gearbox = gearless && waited % again_ms < turn_ms && !(refused & (1u << Egs));
    }

    // the transfer case can sleep until the engine runs; a plug-in hybrid drives without it
    bool asleep() const { return engine_off && !plugIn(index(Egs)); }

    // why the car cannot be switched, or not yet
    const char* obstacle(bool settled) const {
        if (ruledOut()) return "Not supported in this car.";
        if (!settled && !unidentifiable()) return "Still checking the car.";
        if (asleep()) return "Start the engine first.";
        switch (units() & ~present) {
            case 1u << Dsc: return "No answer: DSC.";
            case 1u << Lmv: return "No answer: transfer case.";
            case 1u << Egs: return "No answer: gearbox.";
            default: return "No answer from the car.";
        }
    }

    // a manual car has no P to hold it, so its parking brake has to; null when nothing is missing
    const char* unheld() const {
        if (!manual || brake == brake_set) return NULL;
        return brake == brake_released ? "Set the parking brake." : "No parking brake signal.";
    }

    unsigned wanted() const {
        if (gearless) return (signals & ~refused) | (asks_gearbox ? 1u << Egs : 0);
        if (unidentifiable()) return 0;
        if (!identified()) return units() & ~present;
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

    // something to log; the torque alone is nothing new
    bool differs(const Readings& last) const {
        return last.present != present || last.refused != refused || last.manual != manual || last.brake != brake ||
               last.value[Function] != value[Function] || last.request() != request() || last.source() != source();
    }
};
}
#endif
