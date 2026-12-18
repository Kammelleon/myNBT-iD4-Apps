// SPDX-License-Identifier: GPL-3.0-only
// the one outstanding read and its deadline
#ifndef APPS_FAULT_CODES_READER_FLIGHT_HPP
#define APPS_FAULT_CODES_READER_FLIGHT_HPP

#include "apps/fault-codes/reader/fault_codes.hpp"

namespace faults {

enum { kAnswerMs = 2000, kPendingMs = 5000, kReplyOp = 0xC };

class Flight {
public:
    Flight() : active_(false), done_(false), ecu_(0), sent_ms_(0), until_ms_(0) {}

    void begin(unsigned ecu, long long now_ms) {
        ecu_ = ecu;
        sent_ms_ = now_ms;
        until_ms_ = now_ms + kAnswerMs;
        reply_ = Reply();
        active_ = true;
        done_ = false;
    }

    void cancel() { active_ = done_ = false; }

    // the tunnel has no transaction id: the control unit's byte in the reply is what ties it to the request
    void receive(unsigned op, unsigned src, unsigned target, const uint8_t* p, size_t len, long long now_ms) {
        if (!active_ || now_ms < sent_ms_ || op != kReplyOp || src != target) return;
        const Reply reply = decode(p, len, ecu_);
        if (reply.outcome == kNotOurs) return;
        if (reply.outcome == kPending) {
            until_ms_ = sent_ms_ + kPendingMs;
            return;
        }
        reply_ = reply;
        active_ = false;
        done_ = true;
    }

    // true once with the reply, or with a timeout when the deadline has passed
    bool poll(long long now_ms, Reply& out) {
        if (active_ && now_ms >= until_ms_) {
            active_ = false;
            reply_ = Reply(kTimeout);
            done_ = true;
        }
        if (!done_) return false;
        out = reply_;
        done_ = false;
        return true;
    }

private:
    bool active_, done_;
    unsigned ecu_;
    long long sent_ms_, until_ms_;
    Reply reply_;
};

}

#endif
