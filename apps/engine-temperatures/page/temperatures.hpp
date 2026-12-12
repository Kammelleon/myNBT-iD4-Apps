// SPDX-License-Identifier: GPL-3.0-only
#ifndef ENGINE_TEMPERATURES_VALUES_HPP
#define ENGINE_TEMPERATURES_VALUES_HPP

#include <stdint.h>

namespace temperatures {
enum { missing = -1000, expiry_ms = 15000 };

struct Readings {
    int coolant, oil;
    Readings() : coolant(missing), oil(missing) {}
};

struct Sample {
    Readings values;
    uint64_t received;
    Sample() : received(0) {}

    Readings at(uint64_t now) const {
        return now >= received && now - received < expiry_ms ? values : Readings();
    }
};

inline bool requestDue(uint64_t now, uint64_t received, uint64_t requested) {
    const uint64_t latest = received > requested ? received : requested;
    return !latest || (now >= latest && now - latest >= expiry_ms / 2);
}

// an unanswered request is given up after expiry_ms, so a silent CDS is still asked again
inline bool askDue(uint64_t now, uint64_t received, uint64_t requested, bool waiting) {
    if (waiting && now >= requested && now - requested < expiry_ms) return false;
    return requestDue(now, received, requested);
}

inline unsigned image(unsigned base, int value) {
    if (value == missing) return base;
    return base + 1 + (value < 0 ? 0 : value > 160 ? 160 : value);
}
}
#endif
