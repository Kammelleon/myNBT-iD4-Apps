// SPDX-License-Identifier: GPL-3.0-only
// identify, read and clear the two explicitly addressed control units
#include "apps/fault-codes/reader/hsfz.hpp"
#include "apps/fault-codes/reader/most_transport.hpp"
#include "apps/fault-codes/reader/scan.hpp"
#include <string.h>

namespace faults {
namespace {

class Scan {
public:
    Scan(const Paths& paths, const Operation& op, Millis deadline_ms)
        : paths_(paths), op_(op), deadline_ms_(deadline_ms), next_ms_(0), busy_(false) {}

    std::string run(const std::string& folder) {
        std::string result = op_.header();
        if (op_.clear() && op_.unit != kEngine && op_.unit != kHead) return result + "end failed unit\n";
        if (!op_.clear() || op_.unit == kHead) {
            Hsfz local;
            result += unit(kHead, local, folder);
        }
        if (nowMs() < deadline_ms_ && (!op_.clear() || op_.unit == kEngine)) result += engine(folder);
        if (nowMs() >= deadline_ms_) return result + "end failed timeout\n";
        return result + (busy_ ? "end busy\n" : "end done\n");
    }

private:
    template <class Transport>
    Reply ask(unsigned address, Transport& transport, Service service, const char* step) {
        sleepUntil(std::min(deadline_ms_, next_ms_));
        const Millis started_ms = nowMs();
        if (started_ms < 0 || started_ms >= deadline_ms_) return Reply();
        progress(paths_.progress, op_, address, step);
        const Request request(service);
        const Reply reply = transport.ask(request, deadline_ms_);
        next_ms_ = nowMs() + kSpacingMs;
        logReply(paths_.log, op_, address, service, started_ms, reply);
        return reply;
    }

    std::string unavailable(unsigned address, const std::string& folder, State state) const {
        const Reply reply(state);
        return (op_.clear() ? clearRecord(address, reply) : "") + unitRecord(address, reply, folder, deadline_ms_);
    }

    std::string engine(const std::string& folder) {
        const Millis lock_ms = std::min(deadline_ms_, nowMs() + kLockWaitMs);
        if (lockReader(paths_.lock, lock_ms, busy_, &op_, paths_.progress) < 0)
            return unavailable(kEngine, folder, busy_ ? kBusy : kLink);
        // dsi keeps the registered client and its callbacks until process exit
        static Tunnel tunnel;
        if (!tunnel.open(deadline_ms_)) return unavailable(kEngine, folder, kLink);
        return unit(kEngine, tunnel, folder);
    }

    template <class Transport>
    std::string unit(unsigned address, Transport& transport, const std::string& folder) {
        std::string result;
        if (op_.clear()) result = clearRecord(address, ask(address, transport, kClear, "clearing"));
        const Reply identity = ask(address, transport, kIdentify, "identifying");
        Reply reply = ask(address, transport, kRead, op_.clear() ? "rereading" : "reading");
        memcpy(reply.variant, identity.variant, sizeof reply.variant);
        if (identity.state == kIncomplete && reply.state != kRefused) reply.state = kIncomplete;
        return result + unitRecord(address, reply, folder, deadline_ms_);
    }

    const Paths& paths_;
    const Operation& op_;
    Millis deadline_ms_, next_ms_;
    bool busy_;
};

}

std::string scan(const Paths& paths, const Operation& op, const std::string& folder, Millis deadline_ms) {
    Scan operation(paths, op, deadline_ms);
    return operation.run(folder);
}

}
