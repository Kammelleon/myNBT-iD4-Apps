// SPDX-License-Identifier: GPL-3.0-only
// what the car has to report before the transfer case function may be changed
#ifndef APPS_XDRIVE_SWITCH_CONDITIONS_HPP
#define APPS_XDRIVE_SWITCH_CONDITIONS_HPP
#include "apps/xdrive/vehicle.hpp"
#include "platform/unit-tunnel/unit-tunnel.hpp"

namespace xdrive {
using namespace unit_tunnel;
enum Unit { engine = 0x12, gearbox = 0x18, transfer_case = 0x19, stability = 0x29, high_voltage = 0x3A };
enum { fresh_ms = 2000, idle_from_rpm = 400, idle_to_rpm = 2000 };

// the answers one switch is decided on, all asked after the vehicle was recognised
struct Findings {
    uint64_t asked_ms;  // before the first question, so no measurement is older
    Answer function, request, service, drive_ready, rpm, park, speed;
    bool manual;  // there is no P to ask for: the page watches the parking brake instead

    Findings() : asked_ms(0), manual(false) {}
};

// DA27 holds the position on the display (P is 1, then R, N and D), the lever, which has to rest, and its P button
inline const char* selectorFault(const Answer& park) {
    // GS100A names 3 an invalid signal; the lever of an X6M has no P button and reports it
    enum { released = 0, no_button = 3 };
    if (!park.ok(9) || park.byte(3) || park.byte(5) || park.byte(6) || park.byte(7)) return "selector-unknown";
    if (park.byte(8) != released && park.byte(8) != no_button) return "selector-unknown";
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

// LMV 4004: 02 is service available; 80 emergency controller, 40 position unknown and 20 protection must not be set.
// The table gives 10 no meaning, and the bits below it grade how warm clutch and actuator are.
inline const char* transferCaseFault(const Findings& f) {
    if (!f.request.ok(7) || !f.service.ok(5)) return "transfer-case-unknown";
    if (drive(1, f.request.byte(5)) != all_wheels) return "transfer-case-busy";
    const bool sound = !(f.service.byte(4) & 0xE0);
    // available, but limited for good: "Langzeitschutz aktiv"
    if (f.service.byte(3) == 0x03 && sound) return "transfer-case-wear";
    return f.service.byte(3) == 0x02 && sound ? NULL : "transfer-case-protected";
}

// null when the function may be set; "already" when there is nothing to change
inline const char* obstacle(bool on, bool hybrid, const Findings& f) {
    if (!f.speed.ok(3) || f.speed.byte(2) == 0xFF) return "speed-unknown";
    if (f.speed.byte(2)) return "moving";
    if (const char* fault = f.manual ? NULL : selectorFault(f.park)) return fault;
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
