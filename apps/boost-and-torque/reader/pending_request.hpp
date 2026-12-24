// SPDX-License-Identifier: GPL-3.0-only
// the one outstanding read and its deadline
#ifndef APPS_BOOST_AND_TORQUE_READER_PENDING_REQUEST_HPP
#define APPS_BOOST_AND_TORQUE_READER_PENDING_REQUEST_HPP

#include "apps/boost-and-torque/reader/boost_diagnostics.hpp"

namespace boost {

enum { kAnswerMs = 2000, kPendingMs = 5000 };

// A read through the control unit's temporary list takes three requests and brings both pressures at once.
class Flight {
public:
    Flight() : active_(false), failed_(false), listed_(false), ahead_(false), pairs_(true), target_(0), ecu_(0),
               did_(0), sent_ms_(0), asked_ms_(0), until_ms_(0) {}

    bool begin(unsigned target, unsigned ecu, unsigned did, long long now_ms) {
        if (active_ || failed_) return false;
        target_ = target;
        ecu_ = ecu;
        did_ = did;
        sent_ms_ = asked_ms_ = now_ms;
        until_ms_ = now_ms + kAnswerMs;
        reply_ = Reply();
        active_ = true;
        listed_ = profile().listed && ecu == profile().ecu && (did == profile().live || did == profile().ambient);
        ahead_ = false;
        fill();
        return true;
    }

    std::vector<uint8_t> request() const {
        return listed_ ? diagnostic_list::tunnelled(ecu_, list_.request()) : boost::request(ecu_, did_);
    }

    // a list has its next request ready
    bool ahead() const { return ahead_; }
    bool resume(long long now_ms) {
        if (!active_ || !ahead_ || deadlineReached(now_ms)) return false;
        ahead_ = false;
        asked_ms_ = now_ms;
        until_ms_ = now_ms + kAnswerMs;
        return true;
    }

    // nobody will send the next request
    void abandon() {
        if (ahead_) finish(Reply(kLink));
    }

    void receive(unsigned op, unsigned sender, const uint8_t* p, size_t len, long long now_ms,
                 unsigned dst = 0, unsigned tag = 0) {
        if (!active_ || ahead_ || now_ms < sent_ms_ || poll(now_ms).status != kWaiting) return;
        Reply reply = listed_ ? answer(op, sender, p, len, now_ms) : decode(op, sender, target_, p, len, ecu_, did_);
        reply.dst = dst;
        reply.tag = tag;
        if (reply.status == kPending) {
            until_ms_ = asked_ms_ + kPendingMs;
        } else if (reply.status != kWaiting) {
            reply.at_ms = now_ms;
            reply.took_ms = now_ms - sent_ms_;
            finish(reply);
        }
    }

    Reply poll(long long now_ms) {
        if (active_ && deadlineReached(now_ms)) {
            Reply late(kTimeout);
            late.step = listed_ ? list_.step + 1 : 0;
            finish(late);
        }
        return reply_;
    }

    bool deadlineReached(long long now_ms) const { return now_ms >= until_ms_; }
    bool active() const { return active_; }

private:
    unsigned other() const { return did_ == profile().live ? profile().ambient : profile().live; }

    void fill() {
        list_ = diagnostic_list::List();
        list_.add(did_, 2);
        if (pairs_) list_.add(other(), 2);
    }

    void goOn(long long now_ms) {
        ahead_ = true;
        until_ms_ = now_ms + kAnswerMs;
    }

    Reply answer(unsigned op, unsigned sender, const uint8_t* p, size_t len, long long now_ms) {
        Reply reply = unwrap(op, sender, target_, p, len, ecu_);
        reply.step = list_.step + 1;
        if (reply.status != kValue) return reply;
        unsigned raw[diagnostic_list::max_sources] = {0};
        reply.pair = list_.count > 1;
        switch (list_.answer(p + 9, len - 9, raw, reply.reason)) {
            case diagnostic_list::foreign: return Reply();
            case diagnostic_list::pending: reply.status = kPending; return reply;
            case diagnostic_list::refused:
                reply.status = kNegative;
                if (!reply.pair || !diagnostic_list::lasting(reply.reason)) return reply;
                pairs_ = false;  // from now on one pressure at a time
                fill();
                goOn(now_ms);
                return Reply();
            default: break;
        }
        if (list_.step != diagnostic_list::read_list) {
            list_.step = diagnostic_list::Step(list_.step + 1);
            goOn(now_ms);
            return Reply();
        }
        for (unsigned i = 0; i < sizeof reply.uds && i < len - 9; ++i) reply.uds[i] = p[9 + i];
        reply.raw = raw[0];
        reply.other = raw[1];
        if (!plausible(did_, raw[0]) || (reply.pair && !plausible(other(), raw[1]))) reply.status = kImplausible;
        return reply;
    }

    // The tunnel has no transaction ID. An unresolved request ends this flight's lifetime.
    void finish(const Reply& reply) {
        reply_ = reply;
        active_ = ahead_ = false;
        failed_ = reply.status != kValue;
    }

    bool active_, failed_, listed_, ahead_, pairs_;
    unsigned target_, ecu_, did_;
    long long sent_ms_, asked_ms_, until_ms_;
    diagnostic_list::List list_;
    Reply reply_;
};

}

#endif
