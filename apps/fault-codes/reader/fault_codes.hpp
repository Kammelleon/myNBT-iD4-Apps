// SPDX-License-Identifier: GPL-3.0-only
// request and reply of the UDS fault memory read through the diagnostic tunnel
#ifndef APPS_FAULT_CODES_READER_FAULT_CODES_HPP
#define APPS_FAULT_CODES_READER_FAULT_CODES_HPP

#include <stddef.h>
#include <stdint.h>
#include <vector>

namespace faults {

enum Outcome { kNotOurs, kList, kPending, kRefused, kHeadUnit, kMalformed, kTimeout, kLink };

enum { kTestFailed = 0x01, kPendingDtc = 0x04, kConfirmed = 0x08, kWarningLamp = 0x80 };

struct Fault {
    unsigned code;    // three bytes, as the control unit sent them
    unsigned state;   // status byte
};

struct Reply {
    Outcome outcome;
    unsigned ecu, reason;
    std::vector<Fault> faults;

    explicit Reply(Outcome outcome = kNotOurs) : outcome(outcome), ecu(0), reason(0) {}
};

inline unsigned be16(const uint8_t* p) { return (p[0] << 8) | p[1]; }

// ReportDTCByStatusMask with every status bit
inline std::vector<uint8_t> request(uint8_t ecu) {
    const uint8_t bytes[] = {0x63, 0xF0, 0x31, 0x01, 0x0F, 0x0B, ecu, 0, 3, 0x19, 0x02, 0xFF};
    return std::vector<uint8_t>(bytes, bytes + sizeof(bytes));
}

inline Reply decode(const uint8_t* p, size_t len, unsigned ecu) {
    Reply reply;
    if (!p || len < 5 || be16(p) != 0xF063) return reply;
    if (p[2] == 0x7F && p[3] == 0x31) {
        reply.outcome = p[4] == 0x78 ? kPending : kHeadUnit;
        reply.reason = p[4];
        return reply;
    }
    if (len < 9 || p[2] != 0x71 || p[3] != 1 || be16(p + 4) != 0x0F0B || p[6] != ecu) return reply;
    const size_t n = be16(p + 7);
    if (len - 9 != n) return reply;
    const uint8_t* uds = p + 9;
    reply.ecu = ecu;
    if (n == 3 && uds[0] == 0x7F && uds[1] == 0x19) {
        reply.outcome = uds[2] == 0x78 ? kPending : kRefused;
        reply.reason = uds[2];
        return reply;
    }
    // 59 02 <availability mask>, then four bytes per fault
    if (n < 3 || uds[0] != 0x59 || uds[1] != 0x02 || (n - 3) % 4) {
        reply.outcome = kMalformed;
        return reply;
    }
    for (size_t i = 3; i < n; i += 4)
        reply.faults.push_back(Fault{(unsigned)((uds[i] << 16) | (uds[i + 1] << 8) | uds[i + 2]), uds[i + 3]});
    reply.outcome = kList;
    return reply;
}

inline bool active(const Fault& fault) { return (fault.state & (kTestFailed | kPendingDtc)) != 0; }

}

#endif
