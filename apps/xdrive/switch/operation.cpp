// SPDX-License-Identifier: GPL-3.0-only
// the order of the questions, the single write and the read-back
#include "apps/xdrive/switch/operation.hpp"
#include "platform/idrive/page_runtime.hpp"
#include <stdio.h>

namespace xdrive {
using page_runtime::now_ms;
volatile int cancelled;

namespace {
enum { software = 0xF150, function_id = 0xDBE1, request_id = 0x4002, torque_id = 0x4003, service_id = 0x4004,
       actuator_id = 0x400B, selector_id = 0xDA27, ready_id = 0xDE00, rpm_pid = 0x0C, speed_pid = 0x0D };
enum { shown_bytes = 32 };

// the last moment the measurements still count; only the sending thread reads it, set before the question
uint64_t write_until_ms;

bool mayWrite() { return !cancelled && now_ms() < write_until_ms; }

const char* name(State state) {
    static const char* const names[] = {"silent", "answered", "refused", "tunnel-refused", "pending", "stray",
                                        "withheld", "broken"};
    return names[state];
}

void hex(const uint8_t* bytes, size_t size, char* text) {
    *text = 0;
    for (size_t i = 0; i < size && i < shown_bytes; ++i) text += sprintf(text, "%02X", bytes[i]);
}

void report(const Question& q, const Answer& a, uint64_t from) {
    char question[2 * sizeof q.uds + 1], answer[2 * shown_bytes + 1];
    hex(q.uds, q.size, question);
    hex(a.uds.empty() ? NULL : &a.uds[0], a.uds.size(), answer);
    const uint64_t now = now_ms();
    fprintf(stderr, "nbt_xdrive at=%u.%03u unit=%02X ask=%s %s bytes=%u nrc=%02X elapsed_ms=%u %s\n",
            unsigned(now / 1000), unsigned(now % 1000), q.unit, question, name(a.state), unsigned(a.uds.size()),
            a.code, unsigned(now - from), answer);
}
}

Operation::Operation(Tunnel& tunnel, bool on, uint64_t until_ms) : tunnel_(tunnel), on_(on), until_ms_(until_ms),
                                                                   hybrid_(false) {}

Answer Operation::ask(const Question& question, uint64_t until_ms, Permit permit) {
    const uint64_t from = now_ms();
    const Answer answer = tunnel_.ask(question, until_ms, permit);
    report(question, answer, from);
    usleep(gap_ms * 1000);
    return answer;
}

// Asked once: a late answer to the first question would look like a new measurement.
Answer Operation::read(const Question& question) {
    return cancelled ? Answer(withheld) : ask(question, until_ms_);
}

std::string Operation::givenUp() const {
    return cancelled ? "cancelled" : now_ms() >= until_ms_ ? "late" : "";
}

std::string Operation::recognise() {
    const unsigned dsc = softwareIndex(read(Question::data(stability, software)));
    const unsigned lmv = softwareIndex(read(Question::data(transfer_case, software)));
    const unsigned egs = softwareIndex(read(Question::data(gearbox, software)));
    if (!givenUp().empty()) return givenUp();
    if (!dsc || !lmv || !egs) return "no-answer";
    if (!supported(dsc, lmv, egs)) return "unsupported";
    hybrid_ = plugIn(egs);
    if (!hybrid_) return "";
    const unsigned eme = softwareIndex(read(Question::data(high_voltage, software)));
    return !eme ? "no-answer" : eme == plug_in_eme ? "" : "unsupported";
}

// speed comes last, so the measurement that matters most is the newest at the write
Findings Operation::find() {
    Findings f;
    f.asked_ms = now_ms();
    f.function = read(Question::data(stability, function_id));
    // the way back to all-wheel drive does not wait for the transfer case
    if (!on_ || f.function.byte(3) == 1) f.request = read(Question::data(transfer_case, request_id));
    if (!on_) f.service = read(Question::data(transfer_case, service_id));
    if (hybrid_) f.drive_ready = read(Question::data(high_voltage, ready_id));
    else f.rpm = read(Question::live(rpm_pid));
    f.park = read(Question::data(gearbox, selector_id));
    f.speed = read(Question::live(speed_pid));
    return f;
}

bool Operation::readBack() {
    const uint64_t until = now_ms() + read_back_ms;
    // the head unit can deliver a reply twice, so one pair that fits is not enough
    unsigned fitting = 0;
    while (now_ms() < until) {
        const Answer function = ask(Question::data(stability, function_id), until);
        const Answer request = ask(Question::data(transfer_case, request_id), until);
        // an open question could be answered late, as the next one of its kind
        if (function.state != answered || request.state != answered) return false;
        const bool fits = function.ok(4) && request.ok(7) && function.byte(3) == unsigned(on_) &&
                          drive(function.byte(3), request.byte(5)) == (on_ ? all_wheels : rear_wheels);
        fitting = fits ? fitting + 1 : 0;
        if (fitting == 2) return true;
    }
    return false;
}

std::string Operation::run() {
    std::string outcome = recognise();
    if (!outcome.empty()) return outcome;
    const Findings findings = find();
    outcome = givenUp();
    if (!outcome.empty()) return outcome;
    if (const char* reason = obstacle(on_, hybrid_, findings))
        return std::string(reason) == "already" ? "already" : std::string("blocked-") + reason;
    const uint64_t stale_ms = findings.asked_ms + fresh_ms;
    write_until_ms = stale_ms < until_ms_ ? stale_ms : until_ms_;
    // the answer may come after the last moment for sending
    const Answer answer = ask(Question::set(stability, function_id, on_), now_ms() + Tunnel::pending_ms, &mayWrite);
    if (answer.state == withheld) return cancelled ? "cancelled" : now_ms() >= write_until_ms ? "late" : "no-link";
    if (answer.state == refused) {
        char text[16];
        sprintf(text, "refused-%02X", answer.code & 0xFF);
        return text;
    }
    return readBack() ? "done" : "unconfirmed";
}

void Operation::inspect() {
    const Question extra[] = {Question::data(transfer_case, torque_id), Question::data(transfer_case, service_id),
                              Question::data(transfer_case, actuator_id), Question::faults(stability),
                              Question::faults(transfer_case)};
    for (unsigned i = 0; i < sizeof extra / sizeof extra[0]; ++i)
        if (ask(extra[i], now_ms() + Tunnel::answer_ms).state == broken) return;
}
}
