// SPDX-License-Identifier: GPL-3.0-only
// the questions before the write, the write and the fuel counter read back
#include "apps/particulate-filter/request/operation.hpp"
#include "platform/diagnostic-list/diagnostic-list.hpp"
#include <stdio.h>
#include <string.h>

namespace particulate_request {
using page_runtime::now_ms;
using unit_tunnel::Answer;
using unit_tunnel::Question;

namespace {
enum { engine = 0x12, software = 0xF150, rpm_pid = 0x0C, coolant_pid = 0x05, idle_rpm = 500, warm_c = 75 };
enum { lock_did = 0x44C2, request_did = 0x44BB, mode_did = 0x467E, fuel_did = 0x44BC, running_bit = 2 };
enum { fresh_ms = 5000, due_fuel = 20000 };  // the fuel counter is in 0.01 l

// how a unit's table lays out the filter's service record, and whether it reads through the temporary list
struct Unit {
    unsigned index, size, fuel_at;
    bool listed;
};

const Unit units[] = {
    {0x0F1740, 100, 48, true}, {0x0F18A0, 100, 48, true}, {0x0F1920, 100, 48, true},
    {0x0F1F70, 100, 48, true}, {0x0F1F80, 100, 48, true}, {0x0F1F90, 100, 48, true}, {0x0F1FA0, 100, 48, true},
    {0x0F10A0, 100, 48, true}, {0x0F17B0, 100, 48, true}, {0x0F17B4, 100, 48, true}, {0x0F17B8, 100, 48, true},
    {0x0F17BC, 100, 48, true}, {0x0F1EF0, 100, 48, true},
    {0x0F1FE8, 98, 46, false}, {0x0F1FF0, 98, 46, false}, {0x0F1FF4, 98, 46, false}, {0x0F1FF8, 98, 46, false}
};

class Operation {
public:
    Operation(Link& link, uint64_t until_ms) : link_(link), until_ms_(until_ms), unit_(0) {}

    std::string run(unit_tunnel::Permit wanted) {
        const std::string unknown = recognise();
        if (!unknown.empty()) return unknown;
        const uint64_t asked_ms = now_ms();
        const std::string reason = obstacle();
        if (!reason.empty()) return reason;
        if (now_ms() >= until_ms_ || now_ms() >= asked_ms + fresh_ms) return "late";
        if (!wanted()) return "cancelled";
        return write(wanted);
    }

private:
    Answer ask(const Question& q, unit_tunnel::Permit permit = 0) {
        const Answer a = link_.ask(q, now_ms() + 2000, permit);
        fprintf(stderr, "nbt_dpfreq ask=%02X%02X%02X size=%u state=%d nrc=%02X bytes=%u\n", q.uds[0], q.uds[1],
                q.uds[2], q.size, int(a.state), a.code, unsigned(a.uds.size()));
        return a;
    }

    std::string recognise() {
        const Answer answer = ask(Question::data(engine, software));
        const unsigned index = unit_tunnel::softwareIndex(answer);
        if (!index) return "no-answer";
        for (unsigned i = 0; i < sizeof units / sizeof units[0]; ++i)
            if (units[i].index == index) unit_ = &units[i];
        return unit_ ? "" : "unsupported";
    }

    // one or two values, by the temporary list where the unit needs it
    bool values(const diagnostic_list::Source* source, unsigned count, unsigned* raw) {
        diagnostic_list::List list;
        for (unsigned i = 0; i < count; ++i) list.add(source[i].did, source[i].bytes);
        if (!unit_->listed) {
            for (unsigned i = 0; i < count; ++i) {
                const Answer a = ask(Question::data(engine, source[i].did));
                if (!a.ok(3 + source[i].bytes)) return false;
                raw[i] = 0;
                for (unsigned j = 0; j < source[i].bytes; ++j) raw[i] = (raw[i] << 8) | a.byte(3 + j);
            }
            return true;
        }
        for (int step = diagnostic_list::clear_list; step <= diagnostic_list::read_list; ++step) {
            list.step = diagnostic_list::Step(step);
            const std::vector<uint8_t> bytes = list.request();
            Question q = Question();
            q.unit = engine;
            q.size = uint8_t(bytes.size());
            q.echo = uint8_t(step == diagnostic_list::read_list ? 3 : 4);
            memcpy(q.uds, &bytes[0], bytes.size());
            const Answer a = ask(q);
            // an empty list may refuse to be cleared
            if (step == diagnostic_list::clear_list && a.state == unit_tunnel::refused) continue;
            unsigned read[diagnostic_list::max_sources] = {0, 0}, nrc = 0;
            if (a.state != unit_tunnel::answered ||
                list.answer(&a.uds[0], a.uds.size(), read, nrc) != diagnostic_list::accepted) return false;
            if (step == diagnostic_list::read_list) memcpy(raw, read, count * sizeof *raw);
        }
        return true;
    }

    std::string obstacle() {
        const Answer rpm = ask(Question::live(rpm_pid));
        if (!rpm.ok(4)) return "blocked-unknown";
        if (((rpm.byte(2) << 8) | rpm.byte(3)) < idle_rpm * 4) return "blocked-engine-off";
        const Answer coolant = ask(Question::live(coolant_pid));
        if (!coolant.ok(3)) return "blocked-unknown";
        if (int(coolant.byte(2)) - 40 < warm_c) return "blocked-cold";
        const diagnostic_list::Source state[] = {{lock_did, 1}, {request_did, 1}}, mode[] = {{mode_did, 4}};
        unsigned raw[2], word = 0;
        if (!values(state, 2, raw) || !values(mode, 1, &word) || word == 0xFFFFFFFFu) return "blocked-unknown";
        if (raw[0]) return "blocked-locked";
        if (raw[1] || (word & running_bit)) return "blocked-running";
        // a counter that says due already was asked before, also when a restart made nbt_dpfreq forget it
        const diagnostic_list::Source fuel = {fuel_did, 2};
        unsigned counter = 0;
        if (!values(&fuel, 1, &counter)) return "blocked-unknown";
        return counter + 100 >= due_fuel ? "recent" : "";
    }

    // one write and no retry: without an answer the unit may still have taken it
    std::string write(unit_tunnel::Permit wanted) {
        Question q = Question();
        const uint8_t head[] = {0x2E, 0x5F, 0xB4, 0x04, 0x06, 0x05};
        q.unit = engine;
        q.size = uint8_t(unit_->size);
        q.echo = 3;
        memcpy(q.uds, head, unit_->size == 100 ? sizeof head : 3);  // 06 05: set one value, the fuel counter
        q.uds[unit_->fuel_at] = uint8_t(due_fuel >> 8);
        q.uds[unit_->fuel_at + 1] = uint8_t(due_fuel & 0xFF);
        const Answer a = ask(q, wanted);
        if (a.state == unit_tunnel::withheld) return "cancelled";
        if (a.state == unit_tunnel::refused) {
            char text[16];
            snprintf(text, sizeof text, "refused-%02X", a.code & 0xFF);
            return text;
        }
        if (a.state != unit_tunnel::answered) return "unconfirmed";
        const diagnostic_list::Source fuel = {fuel_did, 2};
        unsigned counter = 0;
        return values(&fuel, 1, &counter) && counter + 100 >= due_fuel ? "done" : "unconfirmed";
    }

    Link& link_;
    const uint64_t until_ms_;
    const Unit* unit_;
};
}

std::string run(Link& link, uint64_t until_ms, unit_tunnel::Permit wanted) {
    return Operation(link, until_ms).run(wanted);
}
}
