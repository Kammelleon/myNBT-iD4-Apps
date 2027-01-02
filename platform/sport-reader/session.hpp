// SPDX-License-Identifier: GPL-3.0-only
// page demand and the lifetime of a single outstanding read
#ifndef PLATFORM_SPORT_READER_SESSION_HPP
#define PLATFORM_SPORT_READER_SESSION_HPP
#include "platform/sport-reader/group.hpp"
#include "platform/sport-reader/records.hpp"

namespace sport {

class Session {
public:
    Session() : dropped_(0), phase_(kReady), status_(kOk), received_(false), sending_(false), lost_(false),
                reply_ms_(0), due_ms_(0), deadline_ms_(0), started_ms_(0), first_ms_(0) {}
    Status status() const { return status_; }
    unsigned metric() const { return rotation_.next(); }
    bool queued() const { return phase_ == kQueued; }
    std::vector<uint8_t> request() const { return group_.request(); }
    const Event& event() const { return event_; }
    // how long until the next read may go, while none is in flight
    long long idleMs(long long now_ms) const {
        return phase_ == kReady && status_ == kOk && due_ms_ > now_ms ? due_ms_ - now_ms : 0;
    }
    // a request is out without its answer
    bool waiting() const { return phase_ == kReading && status_ == kOk && (sending_ || !received_); }
    // the same after any failure: it can still turn up, that of a lost reading until its quiet time is over
    bool unanswered(long long now_ms) const {
        return phase_ == kReading ? !received_ || lost_ : lost_ && now_ms < due_ms_;
    }

    void fail(Status status, const char* error) {
        if (status_ != kOk) return;
        event_.error = error;
        status_ = status;
    }

    bool check(long long now_ms) {
        if (now_ms < 0) fail(kLocal, "clock");
        if (phase_ != kReady && now_ms >= deadline_ms_ && (!received_ || sending_)) {
            if (phase_ == kReading && !sending_) lose("timeout");
            else fail(kExchange, sending_ ? "blocked-send" : "timeout");
        }
        return status_ == kOk;
    }

    void restrictTo(unsigned mask) {
        if (mask > allChannels()) fail(kLocal, "bad-demand");
        if (phase_ == kReady) return;
        dropped_ |= group_.mask() & ~mask;
        if (queued() && !(group_.mask() & ~dropped_)) phase_ = kReady;
    }

    bool queue(unsigned mask, long long now_ms) {
        if (mask > allChannels()) fail(kLocal, "bad-demand");
        mask &= ~rotation_.refused();
        if (!check(now_ms) || !mask || phase_ != kReady || now_ms < due_ms_) return false;
        group_ = rotation_.take(mask);
        phase_ = kQueued;
        event_ = Event(group_.index(0), group_.last());
        received_ = lost_ = false;
        dropped_ = 0;
        deadline_ms_ = now_ms + kReplyMs;
        return true;
    }

    bool begin(unsigned mask, long long now_ms) {
        restrictTo(mask);
        if (!check(now_ms) || !queued()) return false;
        phase_ = kReading;
        started_ms_ = now_ms;
        if (group_.step() < 2) first_ms_ = now_ms;
        event_.step = group_.step();
        sending_ = true;
        received_ = false;
        deadline_ms_ = now_ms + kReplyMs;
        return true;
    }

    void sent(bool success, long long now_ms) {
        if (!check(now_ms)) return;
        if (!sending_ || !success) fail(kLink, "send");
        sending_ = false;
        proceed(now_ms);
    }

    void receive(const uint8_t* p, size_t size, long long now_ms) {
        if (!check(now_ms) || lost_) return;  // a late answer to a lost reading means nothing
        if (phase_ != kReading || received_) { fail(kExchange, "unexpected-reply"); return; }
        Reading reading;
        const Result result = group_.decode(p, size, reading);
        if (result == kPending) { deadline_ms_ = started_ms_ + kPendingMs; return; }
        event_.elapsed_ms = now_ms - first_ms_;
        event_.nrc = reading.nrc;
        if (result == kBad || (result == kRefused && !reading.nrc)) return lose("bad-reply");
        if (result == kRefused && size == 5 && (!passing(reading.nrc) || group_.listed()))  // busy: only this turn
            return lose("hu-nrc", reading.nrc == kUnitSilent);
        if (result == kRefused && !group_.settles(reading.nrc)) return lose("list-nrc");
        received_ = true;
        if (result == kRefused) event_.error = size == 5 ? "hu-nrc" : "ecu-nrc";
        reply_ms_ = now_ms;
        event_.raw = reading.raw;
        event_.bytes = reading.bytes;
        event_.partner_raw = group_.raw(group_.count() - 1);
        proceed(now_ms);
    }

    // the tunnel has no transaction ID, so a failed session cannot accept another read
    bool take(Samples& out, long long now_ms) {
        if (!check(now_ms) || phase_ != kReading || sending_ || !received_) return false;
        phase_ = kReady;
        due_ms_ = now_ms + (lost_ ? kPendingMs : kGapMs) + 1;
        rotation_.done(group_, event_.error && !lost_ && !passing(event_.nrc), lost_);
        out.refuse(rotation_.refused());
        for (unsigned i = 0; !event_.error && i < group_.count(); ++i)
            if (!(dropped_ & bit(group_.index(i)))) out.set(group_.index(i), reply_ms_, group_.raw(i));
        return event_.error || (group_.mask() & ~dropped_);
    }

private:
    enum Phase { kReady, kQueued, kReading };

    // A direct read ends the session, unless the head unit has given the control unit up. That and a list end only this
    // reading: after a quiet time the other channels go on, and this one has its next turn.
    void lose(const char* error, bool given_up = false) {
        if (!group_.listed() && !given_up) { fail(kExchange, error); return; }
        event_.error = error;
        received_ = lost_ = true;
    }

    // the next step of a list, once its last request has left and its answer is in
    void proceed(long long now_ms) {
        if (status_ != kOk || sending_ || !received_ || event_.error || group_.finished()) return;
        group_.advance();
        received_ = false;
        phase_ = kQueued;
        deadline_ms_ = now_ms + kReplyMs;
        due_ms_ = now_ms + kGapMs + 1;  // for a list that is dropped half way
    }

    unsigned dropped_;
    Phase phase_;
    Status status_;
    bool received_, sending_, lost_;
    Rotation rotation_;
    Group group_;
    Event event_;
    long long reply_ms_, due_ms_, deadline_ms_, started_ms_, first_ms_;
};

}
#endif
