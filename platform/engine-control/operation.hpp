// SPDX-License-Identifier: GPL-3.0-only
// one request to the engine unit: recognise the car, look at its conditions, send once and keep it up when asked to
#ifndef PLATFORM_ENGINE_CONTROL_OPERATION_HPP
#define PLATFORM_ENGINE_CONTROL_OPERATION_HPP
#include "platform/engine-control/engine-control.hpp"
#include "platform/unit-tunnel/unit-tunnel.hpp"
#include <string>

namespace engine_control {
using namespace unit_tunnel;
enum { software_id = 0xF150, gap_ms = 250, repeat_ms = 2000, most_misses = 3 };

// the page wants no more of this: it was left, or the driver chose something else
extern volatile int cancelled;

class Operation {
public:
    // until_ms: the last moment the request may leave
    Operation(Tunnel& tunnel, const char* name, uint64_t until_ms);
    // for look and a setting that can be read: is-<number from 0>, is-none, not-readable. Otherwise
    // done, unconfirmed, refused-XX, no-answer, unsupported, blocked-<reason>, cancelled, late, no-link
    std::string run();
    // Repeats a request that has a release until cancelled or iDrive is gone, then sends that. limit_s is an alarm for
    // each round. Returns released or unreleased, or nothing when the first outcome says it all.
    std::string end(const std::string& outcome, unsigned limit_s);

private:
    Answer ask(const Question& question, uint64_t until_ms, Permit permit = NULL);
    std::string identify();
    std::string recognise();
    int active();
    std::string look();
    std::string readBack();
    std::string obstacle();
    Answer send(const Command& command, unsigned answer_ms, Permit permit);
    void count(const Answer& answer);
    bool hold(unsigned limit_s);
    std::string givenUp() const;

    Tunnel& tunnel_;
    const char* const name_;
    const uint64_t until_ms_;
    const Command* command_;
    unsigned engine_;
    bool second_, missing_;  // missing_: a V8 whose second unit did not name itself
    bool sent_, taken_, accepted_;  // taken_: a unit may be following it, because it accepted or gave no answer
};
}
#endif
