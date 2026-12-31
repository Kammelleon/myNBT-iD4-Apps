// SPDX-License-Identifier: GPL-3.0-only
// UDS and OBD questions inside routine 0F0B of the head unit, and the checks of what comes back
#include "platform/unit-tunnel/exchange.hpp"

namespace unit_tunnel {
namespace most = nbt::most;
namespace {
enum { head_unit = 0x63, engine = 0x12, busy_wait = 0x78 };

unsigned be16(const uint8_t* p) { return (unsigned(p[0]) << 8) | p[1]; }

Answer refusal(State state, unsigned code) {
    Answer answer(code == busy_wait ? pending : state);
    answer.code = code;
    return answer;
}
}

Question Question::data(uint8_t unit, unsigned id) {
    const Question q = {unit, 3, 3, {0x22, uint8_t(id >> 8), uint8_t(id)}};
    return q;
}

Question Question::set(uint8_t unit, unsigned id, uint8_t value) {
    const Question q = {unit, 4, 3, {0x2E, uint8_t(id >> 8), uint8_t(id), value}};
    return q;
}

Question Question::live(uint8_t pid) {
    const Question q = {engine, 2, 2, {0x01, pid}};
    return q;
}

Question Question::control(uint8_t unit, const uint8_t* bytes, uint8_t size, uint8_t echo) {
    Question q = {unit, size, echo, {0x2F}};
    for (unsigned i = 0; i < size && i < sizeof q.uds; ++i) q.uds[i] = bytes[i];
    return q;
}

Question Question::memory(uint32_t address, uint8_t count) {
    const Question q = {engine, 8, 1, {0x23, 0x24, uint8_t(address >> 24), uint8_t(address >> 16),
                                       uint8_t(address >> 8), uint8_t(address), 0, count}};
    return q;
}

most::Msg frame(const Question& q, unsigned target) {
    most::Msg m = most::Msg();
    m.dst = target;
    m.fblock = tunnel_block;
    m.inst = tunnel_instance;
    m.fkt = tunnel_function;
    m.varTag = 1;
    m.hdrTag = 0xFFFF;
    const uint8_t routine[] = {head_unit, tunnel_instance, 0x31, 1, 0x0F, 0x0B, q.unit, 0, q.size};
    m.data.assign(routine, routine + sizeof routine);
    m.data.insert(m.data.end(), q.uds, q.uds + q.size);
    return m;
}

bool fromTunnel(const most::View& m, unsigned target, unsigned device) {
    return target && device && m.src == target && m.dst == device && m.op == answer_operation &&
           m.fblock == tunnel_block && m.inst == tunnel_instance && m.fkt == tunnel_function;
}

// the tunnel has no transaction number, so an answer to another question is only told apart by its unit and echo
Answer decode(const Question& q, const uint8_t* p, size_t size) {
    const Answer other(stray);
    if (!p || size < 5 || p[0] != tunnel_instance || p[1] != head_unit) return other;
    if (size == 5 && p[2] == 0x7F && p[3] == 0x31) return refusal(tunnel_refused, p[4]);
    if (size < 10 || p[2] != 0x71 || p[3] != 1 || be16(p + 4) != 0x0F0B || p[6] != q.unit) return other;
    const uint8_t* uds = p + 9;
    const size_t count = be16(p + 7);
    if (count != size - 9) return other;
    if (uds[0] == 0x7F) return count == 3 && uds[1] == q.uds[0] ? refusal(refused, uds[2]) : other;
    if (count < q.echo || uds[0] != q.uds[0] + 0x40) return other;
    for (unsigned i = 1; i < q.echo; ++i)
        if (uds[i] != q.uds[i]) return other;
    Answer answer(answered);
    answer.uds.assign(uds, uds + count);
    return answer;
}

bool findTunnel(const uint8_t* p, size_t size, unsigned& target) {
    if (!p || size < 4 || (size - 4) % 4 || most::rdLe32(p) != (size - 4) / 4) return false;
    unsigned found = 0;
    for (size_t i = 4; i < size; i += 4) {
        const unsigned address = most::rdLe16(p + i);
        if (most::rdLe16(p + i + 2) != ((tunnel_block << 8) | tunnel_instance) || !address) continue;
        if (address == 0xFFFF || (found && found != address)) return false;
        found = address;
    }
    if (target && target != found) return false;
    target = found;
    return true;
}

// three bytes; some units put zeros in front or another byte behind them
unsigned softwareIndex(const Answer& answer) {
    const size_t size = answer.uds.size();
    if (answer.state != answered || size < 6 || size > 10) return 0;
    size_t first = 3;
    while (first + 3 < size && !answer.uds[first]) ++first;
    const unsigned index = (answer.byte(first) << 16) | (answer.byte(first + 1) << 8) | answer.byte(first + 2);
    return index == 0xFFFFFF ? 0 : index;
}
}
