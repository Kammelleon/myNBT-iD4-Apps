// SPDX-License-Identifier: GPL-3.0-only
// what the car has to report before the transfer case function may be changed
#ifndef APPS_XDRIVE_SWITCH_CONDITIONS_HPP
#define APPS_XDRIVE_SWITCH_CONDITIONS_HPP
#include "apps/xdrive/switch/exchange.hpp"
#include "apps/xdrive/vehicle.hpp"

namespace xdrive {
enum { fresh_ms = 2000, idle_from_rpm = 400, idle_to_rpm = 2000 };

// the answers one switch is decided on, all asked after the vehicle was recognised
struct Findings {
    Answer function, request, service, drive_ready, rpm, park, speed;

    // the function is asked first, so no answer that decides about the write is older
    uint64_t oldest() const { return function.at_ms; }
};

// DA27 is the selector's position on the display: P is 1, then R, N and D
inline const char* selectorFault(const Answer& park) {
    if (!park.ok(9) || park.byte(3)) return "selector-unknown";
    for (unsigned i = 5; i < 9; ++i)
        if (park.byte(i)) return "selector-unknown";
    if (park.byte(4) == 1) return NULL;
    return park.byte(4) >= 2 && park.byte(4) <= 4 ? "not-in-park" : "selector-unknown";
}

// a plug-in hybrid can stand with its engine off and still drive, so its EME says whether it is ready
inline const char* driveFault(bool hybrid, const Findings& f) {
    if (hybrid) {
        const unsigned ready = f.drive_ready.byte(8);
        if (!f.drive_ready.ok(28) || ready > 1) return "ready-unknown";
        return ready ? NULL : "not-ready";
    }
    const unsigned raw = (f.rpm.byte(2) << 8) | f.rpm.byte(3);
    if (!f.rpm.ok(4) || raw == 0xFFFF) return "engine-unknown";
    if (raw < idle_from_rpm * 4) return "engine-off";
    return raw > idle_to_rpm * 4 ? "engine-fast" : NULL;
}

// LMV 4004: 0200 is service available with no emergency controller, unknown position or protection
inline const char* transferCaseFault(const Findings& f) {
    if (!f.request.ok(7) || !f.service.ok(5)) return "transfer-case-unknown";
    if (drive(1, f.request.byte(5)) != all_wheels) return "transfer-case-busy";
    return f.service.byte(3) == 0x02 && !f.service.byte(4) ? NULL : "transfer-case-protected";
}

// null when the function may be set; "already" when there is nothing to change
inline const char* obstacle(bool on, bool hybrid, const Findings& f) {
    if (!f.speed.ok(3) || f.speed.byte(2) == 0xFF) return "speed-unknown";
    if (f.speed.byte(2)) return "moving";
    if (const char* fault = selectorFault(f.park)) return fault;
    if (const char* fault = driveFault(hybrid, f)) return fault;
    const unsigned function = f.function.byte(3);
    if (!f.function.ok(4) || function > 1) return "function-unknown";
    if (function == unsigned(on)) {
        if (!f.request.ok(7)) return "transfer-case-unknown";
        return drive(function, f.request.byte(5)) == (on ? all_wheels : rear_wheels) ? "already" : "disagree";
    }
    // back to all-wheel drive also from a state the transfer case does not explain
    return on ? NULL : transferCaseFault(f);
}
}
#endif
