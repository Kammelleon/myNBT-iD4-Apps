// SPDX-License-Identifier: GPL-3.0-only
// which setting is active, read from the engine unit's memory as the tuner's own app does
#include "platform/engine-control/operation.hpp"
#include "platform/idrive/page_runtime.hpp"
#include <stdio.h>
#include <string.h>
#include <unistd.h>

namespace engine_control {
using page_runtime::now_ms;

namespace {
enum { not_readable = -1, no_choice = -2, looks = 3, settle_ms = 500 };

std::string outcomeOf(int setting) {
    char text[16];
    snprintf(text, sizeof text, "is-%d", setting);
    return setting == no_choice ? "is-none" : setting < 0 ? "not-readable" : text;
}
}

std::string Operation::identify() {
    const Answer index = ask(Question::data(engine_unit, software_id), until_ms_);
    engine_ = softwareIndex(index);
    if (!givenUp().empty()) return givenUp();
    return engine_ ? "" : index.state == broken ? "no-link" : "no-answer";
}

// an answer names no address, so nothing is asked after one that stayed out
int Operation::active() {
    const Active* const a = app.active;
    if (!a || a->engine != engine_) return not_readable;
    const Answer mark = ask(Question::memory(a->mark, 4), now_ms() + Tunnel::answer_ms);
    if (!mark.ok(5) || memcmp(&mark.uds[1], a->is_mark, 4)) return not_readable;
    const Answer last = ask(Question::memory(a->last, 1), now_ms() + Tunnel::answer_ms);
    if (!last.ok(2) || last.byte(1) >= a->count) return not_readable;
    if (!last.byte(1)) return no_choice;
    const Answer value = ask(Question::memory(a->value, 1), now_ms() + Tunnel::answer_ms);
    return value.ok(2) && value.byte(1) <= last.byte(1) ? int(value.byte(1)) : int(not_readable);
}

std::string Operation::look() {
    const std::string reason = identify();
    return reason.empty() ? outcomeOf(active()) : reason;
}

// the engine unit took the command; whether it follows shows in its memory
std::string Operation::readBack() {
    const int wanted = settingOf(command_);
    int is = not_readable;
    for (unsigned i = 0; wanted >= 0 && i < looks; ++i) {
        if (i) usleep(settle_ms * 1000);
        is = active();
        if (is < 0 || is == wanted) break;
    }
    return is < 0 ? "done" : outcomeOf(is);
}
}
