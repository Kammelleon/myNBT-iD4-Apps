// SPDX-License-Identifier: GPL-3.0-only
// one change of the transfer case function, from recognising the vehicle to reading back what became of it
#ifndef APPS_XDRIVE_SWITCH_OPERATION_HPP
#define APPS_XDRIVE_SWITCH_OPERATION_HPP
#include "apps/xdrive/switch/conditions.hpp"
#include "platform/unit-tunnel/unit-tunnel.hpp"
#include <string>

namespace xdrive {
enum { gap_ms = 50, settle_ms = 700 };

// the page gave this up: the car moves or the page was left; it counts until the write leaves
extern volatile int cancelled;

class Operation {
public:
    // until_ms: the last moment the write may leave; manual: the car has no gearbox control unit
    Operation(Tunnel& tunnel, bool on, uint64_t until_ms, bool manual);
    // done, already, unconfirmed, refused-XX, blocked-<reason>, cancelled, late, unsupported, no-answer
    std::string run();
    // for the log only: torque, service state and actuator
    void inspect();

private:
    Answer ask(const Question& question, uint64_t until_ms, Permit permit = NULL);
    Answer read(const Question& question);
    // empty when the car is one it works with
    std::string recognise();
    Findings find();
    bool readBack();
    std::string givenUp() const;

    Tunnel& tunnel_;
    const bool on_;
    const uint64_t until_ms_;
    const bool manual_;
    bool hybrid_;
};
}
#endif
