// SPDX-License-Identifier: GPL-3.0-only
// the questions before a request, the request and its repetition
#include "platform/engine-control/operation.hpp"
#include "platform/idrive/page_runtime.hpp"
#include <stdio.h>
#include <string.h>
#include <unistd.h>

namespace engine_control {
using page_runtime::now_ms;
volatile int cancelled;

namespace {
enum { rpm_pid = 0x0C, speed_pid = 0x0D, shown_bytes = 24 };
// only the sending thread reads it, set before the question
uint64_t send_until_ms;

// iDrive started this program; when it dies, nobody is left to take a request back
const pid_t page_process = getppid();
bool wanted() { return !cancelled && getppid() == page_process; }
bool maySend() { return wanted() && now_ms() < send_until_ms; }

const char* name(State state) {
    static const char* const names[] = {"silent", "answered", "refused", "tunnel-refused", "pending", "stray",
                                        "withheld", "broken"};
    return names[state];
}

void hex(const uint8_t* bytes, size_t size, char* text) {
    *text = 0;
    for (size_t i = 0; i < size && i < shown_bytes; ++i) text += sprintf(text, "%02X", bytes[i]);
}
}

Operation::Operation(Tunnel& tunnel, const char* name, uint64_t until_ms)
    : tunnel_(tunnel), name_(name), until_ms_(until_ms), command_(NULL), engine_(0), second_(false),
      missing_(false), sent_(false), taken_(false), accepted_(false) {}

Answer Operation::ask(const Question& question, uint64_t until_ms, Permit permit) {
    char asked[2 * shown_bytes + 1], answered_text[2 * shown_bytes + 1];
    const uint64_t from = now_ms();
    const Answer answer = tunnel_.ask(question, until_ms, permit);
    const uint64_t now = now_ms();
    hex(question.uds, question.size, asked);
    hex(answer.uds.empty() ? NULL : &answer.uds[0], answer.uds.size(), answered_text);
    fprintf(stderr, "%s at=%u.%03u unit=%02X ask=%s %s nrc=%02X elapsed_ms=%u %s\n", app.client, unsigned(now / 1000),
            unsigned(now % 1000), question.unit, asked, name(answer.state), answer.code, unsigned(now - from),
            answered_text);
    usleep(gap_ms * 1000);
    return answer;
}

std::string Operation::givenUp() const {
    return cancelled ? "cancelled" : now_ms() >= until_ms_ ? "late" : "";
}

std::string Operation::recognise() {
    const std::string reason = identify();
    if (!reason.empty()) return reason;
    command_ = supported(engine_) ? find(name_, engine_) : NULL;
    if (!command_) return "unsupported";
    if (app.two_units != engine_) return givenUp();
    second_ = softwareIndex(ask(Question::data(second_engine_unit, software_id), until_ms_)) == engine_;
    missing_ = !second_;
    // what has to be ended again only starts when both units are there to end it
    return !givenUp().empty() ? givenUp() : missing_ && command_->release ? "no-answer" : "";
}

std::string Operation::obstacle() {
    if (command_->min_rpm) {
        const Answer rpm = ask(Question::live(rpm_pid), until_ms_);
        const unsigned raw = (rpm.byte(2) << 8) | rpm.byte(3);
        if (!rpm.ok(4) || raw == 0xFFFF) return "blocked-engine-unknown";
        if (raw < command_->min_rpm * 4) return "blocked-engine-off";
    }
    // the speed comes last, so it is the newest when the request leaves
    if (command_->standing) {
        const Answer speed = ask(Question::live(speed_pid), until_ms_);
        if (!speed.ok(3) || speed.byte(2) == 0xFF) return "blocked-speed-unknown";
        if (speed.byte(2)) return "blocked-moving";
    }
    return givenUp();
}

void Operation::count(const Answer& answer) {
    sent_ = sent_ || answer.state != withheld;
    taken_ = taken_ || (answer.state != withheld && answer.state != refused);
}

// Both engine units of a V8 move their own flap, so both have to accept. Each has the whole time for its answer.
Answer Operation::send(const Command& command, unsigned answer_ms, Permit permit) {
    Question question = Question::control(engine_unit, command.bytes, command.size, command.echo);
    const Answer first = ask(question, now_ms() + answer_ms, permit);
    count(first);
    if (!second_) return first;
    question.unit = second_engine_unit;
    const Answer second = ask(question, now_ms() + answer_ms, permit);
    count(second);
    return first.state == answered ? second : first;
}

std::string Operation::run() {
    if (!strcmp(name_, "look")) return look();
    std::string reason = recognise();
    if (reason.empty()) reason = obstacle();
    if (!reason.empty()) return reason;
    send_until_ms = until_ms_;
    const Answer answer = send(*command_, Tunnel::pending_ms, &maySend);
    accepted_ = answer.state == answered;
    if (accepted_) return missing_ ? "unconfirmed" : readBack();
    if (answer.state == withheld && taken_) return "unconfirmed";
    if (answer.state == withheld) return cancelled ? "cancelled" : now_ms() >= until_ms_ ? "late" : "no-link";
    if (answer.state == refused) {
        char text[16];
        sprintf(text, "refused-%02X", answer.code & 0xFF);
        return text;
    }
    // 25: the head unit passed it on and the engine unit gave no answer
    return answer.state == tunnel_refused ? "no-answer" : "unconfirmed";
}

// Without this the engine unit ends the request by itself after the time the request names.
bool Operation::hold(unsigned limit_s) {
    unsigned misses = accepted_ ? 0 : most_misses;
    while (wanted() && misses < most_misses) {
        alarm(limit_s);
        for (const uint64_t from = now_ms(); wanted() && now_ms() - from < repeat_ms;) usleep(20000);
        if (!wanted()) break;
        misses = send(*command_, Tunnel::write_answer_ms, &wanted).state == answered ? 0 : misses + 1;
    }
    const Command* const back = find(command_->release, engine_);
    for (unsigned i = 0; back && i < most_misses; ++i) {
        alarm(limit_s);
        if (send(*back, Tunnel::write_answer_ms, NULL).state == answered) return true;
    }
    return false;
}

std::string Operation::end(const std::string& outcome, unsigned limit_s) {
    if (!sent_ || !command_->release) return "";
    const bool released = hold(limit_s), open = outcome == "done" || outcome == "unconfirmed";
    if (!taken_ || (released && !open)) return "";
    return released ? "released" : "unreleased";
}
}
