// SPDX-License-Identifier: GPL-3.0-only
// what the reader writes to its log: first values, statistics and why it ended
#ifndef APPS_BOOST_AND_TORQUE_READER_READING_REPORT_HPP
#define APPS_BOOST_AND_TORQUE_READER_READING_REPORT_HPP

#include "apps/boost-and-torque/reader/ram_records.hpp"

namespace boost {

inline int reportFailure(unsigned did, const Reply& reply) {
    char what[96], frame[64] = "";
    int code = 5;
    switch (reply.status) {
        case kNegative: snprintf(what, sizeof what, "DME refused (NRC %02X)", reply.reason); break;
        case kHeadUnit: snprintf(what, sizeof what, "head unit refused (NRC %02X)", reply.reason); break;
        case kImplausible: snprintf(what, sizeof what, "implausible pressure (raw %04X)", reply.raw); break;
        case kTimeout: snprintf(what, sizeof what, "diagnostic reply timed out"); break;
        case kSendBlocked:
            snprintf(what, sizeof what, "reply received, but the MOST send did not return");
            code = 3;
            break;
        default: snprintf(what, sizeof what, "MOST link lost or send failed"); code = 3;
    }
    if (reply.step) snprintf(frame, sizeof frame, " list_step=%u", reply.step);
    // the frame that ended the run, for failures that came from one
    if (reply.status == kNegative || reply.status == kHeadUnit || reply.status == kImplausible)
        snprintf(frame, sizeof frame, " sender=%04X dst=%04X hdrTag=%08X list_step=%u", reply.sender, reply.dst,
                 reply.tag, reply.step);
    char line[192];
    if (did) snprintf(line, sizeof line, "nbt_boost: DID %04X: %s%s\n", did, what, frame);
    else snprintf(line, sizeof line, "nbt_boost: %s%s\n", what, frame);
    fputs(line, stderr);
    return code;
}

struct Stats {
    unsigned requests, replies;
    long long min_ms, sum_ms, max_ms;

    Stats() : requests(0), replies(0), min_ms(0), sum_ms(0), max_ms(0) {}

    void accept(const Reply& reply) {
        const long long ms = reply.took_ms;
        if (!replies || ms < min_ms) min_ms = ms;
        if (ms > max_ms) max_ms = ms;
        ++replies;
        sum_ms += ms;
    }

    void print(unsigned long long skipped, unsigned period_ms) const {
        if (logRoom()) fprintf(stderr,
                "nbt_boost: requests=%u replies=%u min/avg/max_ms=%lld/%lld/%lld skipped_slots=%llu period=%u\n",
                requests, replies, min_ms, replies ? sum_ms / replies : 0, max_ms, skipped, period_ms);
    }
};

// one statistics line every ten seconds, only after a request
class Report {
public:
    explicit Report(long long start_ms) : due_ms_(start_ms + 10000), skips_(0), live_(false), ambient_(false) {}

    // the first value of each pressure goes to the log as it came
    void accept(unsigned did, const Reply& reply) {
        stats.accept(reply);
        bool& seen = did == profile().live ? live_ : ambient_;
        if (!seen && logRoom()) {
            fprintf(stderr, "nbt_boost: first DID %04X raw=%u reply_ms=%lld", did, reply.raw, reply.took_ms);
            if (reply.pair) fprintf(stderr, " other_raw=%u", reply.other);
            fputs(reply.step ? " through the list\n" : "\n", stderr);
        }
        seen = true;
    }

    void tick(long long now_ms, const Schedule& schedule) {
        if (now_ms < due_ms_) return;
        if (stats.requests) stats.print(schedule.skipped() - skips_, schedule.period());
        skips_ = schedule.skipped();
        stats = Stats();
        due_ms_ += ((now_ms - due_ms_) / 10000 + 1) * 10000;
    }

    Stats stats;

private:
    long long due_ms_;
    unsigned long long skips_;
    bool live_, ambient_;
};

}

#endif
