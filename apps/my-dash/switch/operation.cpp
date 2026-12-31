// SPDX-License-Identifier: GPL-3.0-only
// the order of the questions, the single command and the read-back
#include "apps/my-dash/switch/operation.hpp"
#include "platform/idrive/page_runtime.hpp"
#include <stdio.h>

namespace dash {
using page_runtime::now_ms;
volatile int cancelled;

namespace {
enum { drive_id = 0x400B, rpm_pid = 0x0C, speed_pid = 0x0D, no_speed = 0xFF, no_rpm = 0xFFFF };

// only the sending thread reads it, set before the first question
uint64_t write_until_ms;

bool mayWrite() { return !cancelled && now_ms() < write_until_ms; }

// a signal ends a sleep early
void rest(unsigned ms) {
    for (const uint64_t from = now_ms(); now_ms() - from < ms;) usleep(20000);
}

const char* name(State state) {
    static const char* const names[] = {"silent", "answered", "refused", "tunnel-refused", "pending", "stray",
                                        "withheld", "broken"};
    return names[state];
}

void report(const Question& q, const Answer& a, uint64_t from) {
    char question[2 * sizeof q.uds + 1] = "";
    for (unsigned i = 0; i < q.size; ++i) sprintf(question + 2 * i, "%02X", q.uds[i]);
    const uint64_t now = now_ms();
    fprintf(stderr, "nbt_switch at=%u.%03u unit=%02X ask=%s %s bytes=%u nrc=%02X elapsed_ms=%u\n",
            unsigned(now / 1000), unsigned(now % 1000), q.unit, question, name(a.state),
            unsigned(a.uds.size()), a.code, unsigned(now - from));
}
}

Operation::Operation(Tunnel& tunnel, uint64_t until_ms) : tunnel_(tunnel) { write_until_ms = until_ms; }

Answer Operation::ask(const Question& question, unsigned wait_ms, Permit permit) {
    const uint64_t from = now_ms();
    const Answer answer = tunnel_.ask(question, from + wait_ms, permit);
    report(question, answer, from);
    rest(gap_ms);
    return answer;
}

std::string Operation::command(const Question& question) {
    const Answer answer = ask(question, Tunnel::pending_ms, &mayWrite);
    if (answer.state == answered) return "";
    if (answer.state == withheld) return cancelled ? "cancelled" : now_ms() >= write_until_ms ? "late" : "no-link";
    if (answer.state != refused) return "no-answer";
    char text[16];
    sprintf(text, "refused-%02X", answer.code & 0xFF);
    return text;
}

Drive Operation::drive() { return driveOf(ask(Question::data(transfer_case, drive_id), Tunnel::answer_ms)); }

// the engine unit reports the flap's position and not who set it, so its answer to the command has to do
std::string Operation::setFlap(Flap flap) {
    const std::string fault = command(Question::setFlap(flap));
    return fault.empty() ? "done" : fault;
}

// another map can change the torque at once, so the car has to stand; the speed is read last
std::string Operation::setMap(unsigned wanted) {
    const int before = map();
    if (before == no_multimap) return "no-multimap";
    const Answer speed = ask(Question::live(speed_pid), Tunnel::answer_ms);
    if (!speed.ok(3) || speed.byte(2) == no_speed) return "no-answer";
    if (speed.byte(2)) return "moving";
    const std::string fault = command(Question::setMap(wanted));
    if (!fault.empty()) return fault;
    for (unsigned i = 0; before >= 0 && i < looks; ++i) {
        if (map() == int(wanted)) return "done";
        rest(settle_ms);
    }
    return before >= 0 ? "unconfirmed" : "done";
}

// full fan and pump load the battery, so the engine has to run for it
std::string Operation::setCooling(Cooling cooling) {
    std::string fault = cooling == cooling_most ? engineRuns() : "";
    if (fault.empty()) fault = command(Question::setCooling(cooling));
    return fault.empty() ? "done" : fault;
}

std::string Operation::engineRuns() {
    const Answer rpm = ask(Question::live(rpm_pid), Tunnel::answer_ms);
    if (!rpm.ok(4)) return "no-answer";
    // quarters of a revolution
    const unsigned raw = rpm.byte(2) << 8 | rpm.byte(3);
    return raw < idle_from_rpm * 4 || raw == no_rpm ? "engine-off" : "";
}

std::string Operation::setDrive(Drive wanted) {
    const std::string stopped = engineRuns();
    if (!stopped.empty()) return stopped;
    const Drive before = drive();
    if (before == unknown_drive) return "mode-unknown";
    if (before == wanted) return "done";
    const std::string fault = command(Question::setDrive(wanted));
    if (!fault.empty()) return fault;
    for (unsigned i = 0; i < looks; ++i) {
        rest(settle_ms);
        if (drive() == wanted) return "done";
    }
    return "unconfirmed";
}
}
