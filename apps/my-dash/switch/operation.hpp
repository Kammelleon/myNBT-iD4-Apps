// SPDX-License-Identifier: GPL-3.0-only
// one change of the map, the exhaust flap, the cooling or the drive, from the checks to reading back what became of it
#ifndef APPS_MY_DASH_SWITCH_OPERATION_HPP
#define APPS_MY_DASH_SWITCH_OPERATION_HPP
#include "apps/my-dash/switch/tunnel.hpp"
#include <string>

namespace dash {
enum { gap_ms = 50, settle_ms = 500, looks = 3, idle_from_rpm = 400, maps = 4 };

// the page gave this up; it counts until the command leaves
extern volatile int cancelled;

class Operation {
public:
    // until_ms: the last moment the command may leave
    Operation(Tunnel& tunnel, uint64_t until_ms);
    // done, refused-XX, unconfirmed, cancelled, late, no-link, no-answer; the drive also engine-off, mode-unknown,
    // the cooling engine-off, the map moving or no-multimap
    std::string setMap(unsigned map);
    // map-1 to map-4, no-multimap, or not-readable
    std::string lookAtMap();
    std::string setFlap(Flap flap);
    std::string setCooling(Cooling cooling);
    std::string setDrive(Drive drive);

private:
    Answer ask(const Question& question, unsigned wait_ms, Permit permit = NULL);
    // empty when the control unit took the command
    std::string command(const Question& question);
    // empty with the engine running
    std::string engineRuns();
    Drive drive();
    // 0 to 3, or one of these
    enum { not_readable = -1, no_multimap = -2 };
    int map();

    Tunnel& tunnel_;
};
}
#endif
