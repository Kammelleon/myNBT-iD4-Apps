// SPDX-License-Identifier: GPL-3.0-only
// continuous reads while the page wants them
#ifndef APPS_BOOST_AND_TORQUE_READER_CONTINUOUS_READING_HPP
#define APPS_BOOST_AND_TORQUE_READER_CONTINUOUS_READING_HPP

#include "apps/boost-and-torque/reader/command_line.hpp"
#include "apps/boost-and-torque/reader/most_transport.hpp"
#include "apps/boost-and-torque/reader/reading_report.hpp"

namespace boost {

class Want {
public:
    Want() : period_ms(0), refresh_ms(0) {}

    void refresh(long long now_ms, unsigned override_ms, Schedule& schedule) {
        if (now_ms < refresh_ms) return;
        period_ms = readWantPeriod(override_ms);
        refresh_ms = now_ms + kMinPeriodMs;
        if (period_ms) schedule.setPeriod(period_ms);
    }

    void invalidate() {
        period_ms = 0;
        refresh_ms = 0;
    }

    unsigned period_ms;
    long long refresh_ms;
};

// An unanswered list can still answer, so the lock is kept while it may meet the next program's request.
inline void outlastAnswer(const char* stop_path) {
    const long long until_ms = nowMs() + kPendingMs;
    for (long long now_ms = nowMs(); now_ms >= 0 && now_ms < until_ms; now_ms = nowMs()) {
        if (stop || stopRequested(stop_path)) return;
        usleep(50000);
    }
}

inline int endWith(unsigned did, const Reply& reply, const char* stop_path) {
    const int code = reportFailure(did, reply);
    if (reply.status == kTimeout && reply.step) outlastAnswer(stop_path);
    return code;
}

inline int continuous(Transport& tunnel, const Options& opts, long long start_ms,
                      const char* stop_path = RAM3_BOOST_STOP) {
    const long long end_ms = start_ms + 1000LL * opts.seconds;
    long long wanted_ms = start_ms;
    Report report(start_ms);
    Schedule schedule(start_ms, opts.period_ms ? opts.period_ms : unsigned(kDefaultPeriodMs));
    Want want;
    Samples samples;
    unsigned did = 0;
    bool counted = false;
    while (!stop && !stopRequested(stop_path)) {
        const long long now_ms = nowMs();
        if (now_ms < 0) return 6;
        if (tunnel.linkLost()) return reportFailure(did, Reply(kLink));
        if (did) {
            const Exchange x = tunnel.poll(now_ms);
            if (!counted && x.sent_ms >= 0) {
                ++report.stats.requests;
                counted = true;
            }
            if (x.reply.status == kValue) {
                schedule.returned(did, x.returned_ms);
                report.accept(did, x.reply);
                samples.accept(did, x.reply);
                if (!samples.publish()) return 6;
            } else if (x.reply.status == kNoWant) {
                want.invalidate();
            } else if (x.reply.status != kWaiting) {
                return endWith(did, x.reply, stop_path);
            }
            if (x.reply.status != kWaiting) did = 0;
        }
        const bool finished = opts.seconds && now_ms >= end_ms;
        if (!did && !finished) want.refresh(now_ms, opts.period_ms, schedule);
        if (want.period_ms) wanted_ms = now_ms;
        const unsigned next = !did || counted ? schedule.take(now_ms, !did && !finished && want.period_ms) : 0;
        report.tick(now_ms, schedule);
        if (!did && finished) break;
        if (!did && opts.idle_exit && now_ms - wanted_ms >= 1000LL * opts.idle_exit) break;
        if (next) {
            did = next;
            counted = false;
            tunnel.submit(profile().ecu, did, want.period_ms, now_ms);
        }
        const long long gap = !did && want.period_ms ? schedule.waitMs(now_ms) : 0;
        const bool idle = !did && !want.period_ms && want.refresh_ms > now_ms;
        usleep(idle ? (want.refresh_ms - now_ms) * 1000 : gap > 25 ? 25000 : gap > 5 ? gap * 1000 : 5000);
    }
    return 0;
}

}

#endif
