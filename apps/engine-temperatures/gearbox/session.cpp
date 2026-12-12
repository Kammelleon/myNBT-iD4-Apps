// SPDX-License-Identifier: GPL-3.0-only
// enforce the probe, polling cadence and exit conditions
#include "apps/engine-temperatures/gearbox/session.h"
#include <stdio.h>

namespace gearbox {
namespace {
const tunnel::Read kOilTemperature = {0x18, 0xDA12};
}

Session::Session(const Options& options, long long start_ms, Ports& ports)
    : ports_(ports), period_ms_(options.period_ms), idle_ms_(1000LL * options.idle_s), phase_(Acquiring),
      due_ms_(start_ms + tunnel::kLockWaitMs), summary_ms_(start_ms + kSummaryMs), value_ms_(-1), last_raw_(-1),
      failures_(0), seen_pending_(0), probed_(false), output_failed_(false) {}

bool Session::tick(long long now_ms, long long idle_ms, bool stopped) {
    if (phase_ == Finished) return false;
    if (stopped) finish(now_ms, "signal");
    else if (now_ms < 0) finish(now_ms, "clock");
    else if (phase_ != Acquiring && !ports_.held()) finish(now_ms, "busy");
    else if (idle_ms >= idle_ms_) finish(now_ms, "idle");
    if (phase_ == Finished) return false;

    if (now_ms >= summary_ms_) {
        ports_.summary(stats_);
        stats_ = Stats();
        summary_ms_ = now_ms + kSummaryMs;
    }
    switch (phase_) {
        case Acquiring: acquire(now_ms); break;
        case Registering: {
            const tunnel::Connection connection = ports_.connection();
            if (connection == tunnel::Ready && now_ms < due_ms_) ask(now_ms);
            else if (connection == tunnel::Disconnected || now_ms >= due_ms_) finish(now_ms, "link");
            break;
        }
        case Scheduled: if (now_ms >= due_ms_) ask(now_ms); break;
        case Reading: accept(ports_.poll(now_ms), now_ms); break;
        case Finished: break;
    }
    return phase_ != Finished;
}

void Session::acquire(long long now_ms) {
    const tunnel::ReaderLock::Result lock = ports_.lock(now_ms, due_ms_);
    if (lock == tunnel::ReaderLock::Waiting) return;
    if (lock != tunnel::ReaderLock::Held) {
        finish(now_ms, "busy");
        return;
    }
    phase_ = Registering;
    due_ms_ = now_ms + kConnectMs;
    publish(Waiting, now_ms, "probe");
    if (phase_ != Finished && !ports_.start()) finish(now_ms, "link");
}

void Session::ask(long long now_ms) {
    due_ms_ = now_ms + period_ms_;
    if (ports_.connection() != tunnel::Ready || !ports_.ask(kOilTemperature, now_ms)) {
        fail(now_ms, "link");
        return;
    }
    ++stats_.asked;
    seen_pending_ = 0;
    phase_ = Reading;
}

void Session::accept(const tunnel::Reply& reply, long long now_ms) {
    stats_.pending += reply.pending - seen_pending_;
    seen_pending_ = reply.pending;
    if (reply.status == tunnel::Waiting) return;
    if (now_ms >= due_ms_) due_ms_ = now_ms + period_ms_;
    stats_.answer(reply);
    if (reply.status == tunnel::Positive) {
        probed_ = true;
        const int temperature = celsius(reply.raw);
        if (temperature < -40 || temperature > 180) {
            char reason[16];
            snprintf(reason, sizeof reason, "raw-%04X", reply.raw);
            fail(now_ms, reason, reply.raw);
            return;
        }
        failures_ = 0;
        last_raw_ = reply.raw;
        value_ms_ = now_ms;
        phase_ = Scheduled;
        publish(Value, now_ms, "ok", last_raw_);
    } else if (reply.status == tunnel::Timeout) {
        fail(now_ms, "timeout");
    } else if (reply.status == tunnel::InnerNegative || reply.status == tunnel::OuterNegative) {
        char reason[16];
        const char* layer = reply.status == tunnel::InnerNegative ? "inner" : "outer";
        snprintf(reason, sizeof reason, "%s-%02X", layer, reply.nrc);
        fail(now_ms, reason);
    } else {
        fail(now_ms, "link");
    }
}

void Session::fail(long long now_ms, const char* reason, int raw) {
    if (!probed_ || ++failures_ == 3) {
        finish(now_ms, reason, raw);
        return;
    }
    phase_ = Scheduled;
    if (raw >= 0) publish(Invalid, now_ms, reason, raw);
    else if (last_raw_ >= 0) publish(Stale, now_ms, reason, last_raw_);
    else publish(Waiting, now_ms, reason);
}

void Session::finish(long long now_ms, const char* reason, int raw) {
    phase_ = Finished;
    ports_.halt();
    publish(Unavailable, now_ms, reason, raw);
}

void Session::publish(State state, long long now_ms, const char* reason, int raw) {
    const long long age_ms = value_ms_ >= 0 && now_ms >= value_ms_ ? now_ms - value_ms_ : -1;
    Record record = {state, last_raw_ >= 0 ? celsius(last_raw_) : 0, raw, age_ms, {}};
    snprintf(record.reason, sizeof record.reason, "%s", reason);
    if (!ports_.publish(record)) {
        output_failed_ = true;
        phase_ = Finished;
        ports_.halt();
    }
}

int celsius(unsigned raw) {
    const int signed_raw = raw < 0x8000 ? int(raw) : int(raw) - 0x10000;
    return signed_raw - 48;
}

}
