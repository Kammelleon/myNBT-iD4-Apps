// SPDX-License-Identifier: GPL-3.0-only
// which map is active: the bytes MHD's own app reads when its live page opens
#include "apps/my-dash/switch/operation.hpp"

namespace dash {
namespace {
// 004B is 3 with four maps flashed and 0 without a MultiMap; recorded on an N55 with engine unit 0F1910 only
enum { software_id = 0xF150, software = 0x0F1910, tune_name = 0x801FFA40, active = 0x8FE80045, last = 0x8FE8004B };

bool isKnown(const Answer& a) {
    return a.ok(6) && (a.byte(3) << 16 | a.byte(4) << 8 | a.byte(5)) == unsigned(software);
}
bool isMhd(const Answer& a) {
    return a.ok(5) && a.byte(1) == 'M' && a.byte(2) == 'H' && a.byte(3) == 'D' && a.byte(4) == '2';
}
}

int Operation::map() {
    if (!isKnown(ask(Question::data(engine, software_id), Tunnel::answer_ms))) return not_readable;
    if (!isMhd(ask(Question::memory(uint32_t(tune_name), 4), Tunnel::answer_ms))) return not_readable;
    const Answer top = ask(Question::memory(uint32_t(last), 1), Tunnel::answer_ms);
    if (!top.ok(2) || top.byte(1) >= maps) return not_readable;
    if (!top.byte(1)) return no_multimap;
    const Answer is = ask(Question::memory(uint32_t(active), 1), Tunnel::answer_ms);
    return is.ok(2) && is.byte(1) <= top.byte(1) ? int(is.byte(1)) : int(not_readable);
}

std::string Operation::lookAtMap() {
    const int is = map();
    if (is < 0) return is == no_multimap ? "no-multimap" : "not-readable";
    return std::string("map-") + char('1' + is);
}
}
