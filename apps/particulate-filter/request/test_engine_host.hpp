// SPDX-License-Identifier: GPL-3.0-only
// answers as an engine control unit does, with its temporary list
#ifndef APPS_PARTICULATE_FILTER_REQUEST_TEST_ENGINE_HOST_HPP
#define APPS_PARTICULATE_FILTER_REQUEST_TEST_ENGINE_HOST_HPP
#include "apps/particulate-filter/request/operation.hpp"
#include <string.h>
#include <vector>

using unit_tunnel::Answer;
using unit_tunnel::Question;

inline bool yes() { return true; }
inline bool no() { return false; }

struct Engine : particulate_request::Link {
    unsigned index, rpm, coolant_c, lock, request, mode, fuel, refuse, silent_did;
    bool lose_answer, ignore_write, listed;
    std::vector<unsigned> list;
    std::vector<Question> writes;

    Engine() : index(0x0F1740), rpm(800), coolant_c(90), lock(0), request(0), mode(0), fuel(1200), refuse(0),
               silent_did(0), lose_answer(false), ignore_write(false), listed(false) {}

    static void put(std::vector<uint8_t>& out, unsigned value, unsigned bytes) {
        while (bytes--) out.push_back(uint8_t(value >> (8 * bytes)));
    }
    static unsigned width(unsigned did) { return did == 0x467E ? 4 : did == 0x44BC ? 2 : 1; }
    unsigned value(unsigned did) const {
        return did == 0x44C2 ? lock : did == 0x44BB ? request : did == 0x467E ? mode : fuel;
    }

    Answer ask(const Question& q, uint64_t, unit_tunnel::Permit permit) {
        if (permit && !permit()) return Answer(unit_tunnel::withheld);
        Answer a(unit_tunnel::answered);
        a.uds.assign(q.uds, q.uds + q.echo);
        a.uds[0] = uint8_t(q.uds[0] + 0x40);
        const unsigned did = (q.uds[1] << 8) | q.uds[2];
        if (q.uds[0] == 0x01) {
            put(a.uds, q.uds[1] == 0x0C ? rpm * 4 : coolant_c + 40, q.uds[1] == 0x0C ? 2 : 1);
        } else if (q.uds[0] == 0x2C) {
            listed = true;
            if (q.uds[1] == 3) list.clear();
            for (unsigned i = 4; q.uds[1] == 1 && i < q.size; i += 4) list.push_back((q.uds[i] << 8) | q.uds[i + 1]);
        } else if (q.uds[0] == 0x2E) {
            writes.push_back(q);
            if (refuse) {
                Answer refusal(unit_tunnel::refused);
                refusal.code = refuse;
                return refusal;
            }
            if (!ignore_write) fuel = 20000;
            if (lose_answer) return Answer(unit_tunnel::silent);
        } else if (did == 0xF150) {
            if (!index) return Answer(unit_tunnel::silent);
            put(a.uds, index, 3);
        } else if (did == 0xF303) {
            for (unsigned i = 0; i < list.size(); ++i) {
                if (list[i] == silent_did) return Answer(unit_tunnel::silent);
                put(a.uds, value(list[i]), width(list[i]));
            }
        } else {
            if (did == silent_did) return Answer(unit_tunnel::silent);
            put(a.uds, value(did), width(did));
        }
        return a;
    }
};
#endif
