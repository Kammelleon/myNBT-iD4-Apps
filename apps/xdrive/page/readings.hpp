// SPDX-License-Identifier: GPL-3.0-only
// visit-scoped control unit identification and paired DSC and LMV readbacks
#ifndef APPS_XDRIVE_PAGE_READINGS_HPP
#define APPS_XDRIVE_PAGE_READINGS_HPP
#include <stdint.h>

namespace xdrive {
enum Field { Dsc, Lmv, Egs, Function, Target, Count };
enum State { Checking, Unavailable, Unsupported, On, Off, OffE8, Standby, Fallback, Unknown };
enum { identities = 7, signals = 24, wait_ms = 9000, lifetime_ms = 1800, skew_ms = 950 };

struct Readings {
    unsigned value[Count], present, refused, source, target_raw;
    uint64_t stamp[Count], start_ms;
    bool stale;

    Readings() : value(), present(0), refused(0), source(0), target_raw(0), stamp(), start_ms(0), stale(false) {}

    bool supported() const {
        return (present & identities) == identities &&
               value[Dsc] == 0x0F1BD0 && value[Lmv] == 0x0F1480 && value[Egs] == 0x0F14B0;
    }

    unsigned wanted() const {
        if (refused) return 0;
        if ((present & identities) != identities) return identities & ~present;
        return supported() ? signals : 0;
    }

    void reject(unsigned i) {
        if (i >= Count) return;
        refused |= 1u << i;
        present &= identities & ~(1u << i);
    }

    void accept(unsigned i, unsigned raw, uint64_t ms) {
        if (i >= Count || !ms || ms <= stamp[i] || !(wanted() & (1u << i))) return;
        if ((i < Function && (!raw || raw > 0xFFFFFF)) || (i == Function && raw > 255)) {
            reject(i);
            return;
        }
        // the third data byte qualifies requested torque; the fourth belongs to the source ECU
        if (i == Target) {
            source = raw & 255;
            target_raw = raw;
        }
        value[i] = i == Target ? (raw >> 8) & 255 : raw;
        stamp[i] = ms;
        present |= 1u << i;
        if ((present & signals) == signals) stale = false;
    }

    void expire(uint64_t ms) {
        if (!start_ms) start_ms = ms;
        for (unsigned i = Function; i < Count; ++i) {
            if (!(present & (1u << i))) continue;
            if (ms < stamp[i] || ms - stamp[i] > lifetime_ms) {
                present &= ~(1u << i);
                stale = true;
            }
        }
        if (ms < start_ms || (ms - start_ms > wait_ms && (present & signals) != signals)) stale = true;
    }

    State state() const {
        if (refused) return Unavailable;
        if ((present & identities) == identities && !supported()) return Unsupported;
        if (stale) return Unavailable;
        if ((present & signals) != signals) return Checking;
        const uint64_t a = stamp[Function], b = stamp[Target];
        if ((a > b ? a-b : b-a) > skew_ms) return Unavailable;
        const unsigned f = value[Function], q = value[Target];
        if (q >= 0x60 && q <= 0x62) return Fallback;
        if (q == 0xE0) return Standby;
        if (source != 1) return Unknown;
        if (f == 1 && q == 0x20) return On;
        if (f == 0 && (q == 0x28 || q == 0x70)) return Off;
        if (f == 0 && q == 0xE8) return OffE8;
        return Unknown;
    }
};
}
#endif
