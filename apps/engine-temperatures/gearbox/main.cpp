// SPDX-License-Identifier: GPL-3.0-only
// standalone gearbox reader for the Engine temperatures page
#include "apps/engine-temperatures/gearbox/heartbeat.h"
#include "apps/engine-temperatures/gearbox/session.h"
#include "core/contract/ram3_package.h"
#include <signal.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

namespace gearbox {
namespace {

const char kLockPath[] = RAM3_ROOT "/boost-and-torque-reader.lock";
volatile sig_atomic_t stopped = 0;

void stop(int) { stopped = 1; }

bool installSignals() {
    struct sigaction action = {};
    action.sa_handler = &stop;
    return sigemptyset(&action.sa_mask) == 0 && sigaction(SIGTERM, &action, NULL) == 0 &&
           sigaction(SIGINT, &action, NULL) == 0 && signal(SIGPIPE, SIG_IGN) != SIG_ERR;
}

bool safeOutput(const char* path) {
    if (!strcmp(path, kLockPath)) return false;
    struct stat output, lock;
    return stat(path, &output) != 0 || stat(kLockPath, &lock) != 0 ||
           output.st_dev != lock.st_dev || output.st_ino != lock.st_ino;
}

class Reader : public Ports {
public:
    explicit Reader(const Options& options)
        : options_(options), lock_(kLockPath), transport_(&permit, this), last_state_(-1), pending_logged_(false) {}

    tunnel::ReaderLock::Result lock(long long now_ms, long long deadline_ms) {
        return lock_.waitUntil(now_ms, deadline_ms);
    }
    bool held() { return lock_.held(); }
    bool start() { return transport_.start(); }
    tunnel::Connection connection() { return transport_.connection(); }
    bool ask(tunnel::Read read, long long now_ms) {
        pending_logged_ = false;
        return transport_.submit(read, now_ms);
    }
    tunnel::Reply poll(long long now_ms) {
        const tunnel::Reply reply = transport_.poll(now_ms);
        if (options_.verbose && reply.pending && !pending_logged_) {
            fprintf(stderr, "nbt_gearbox: response pending\n");
            pending_logged_ = true;
        }
        return reply;
    }
    void halt() { transport_.halt(); }

    bool publish(const Record& record) {
        if (last_state_ != record.state || options_.verbose) {
            char value[24] = {}, raw[8] = "-";
            if (record.state == Value || record.state == Stale)
                snprintf(value, sizeof value, " celsius=%d", record.celsius);
            if (record.raw >= 0) snprintf(raw, sizeof raw, "%04X", unsigned(record.raw) & 0xFFFF);
            fprintf(stderr, "nbt_gearbox: state=%s reason=%s raw=%s age_ms=%lld%s\n",
                    stateName(record.state), record.reason, raw, record.age_ms, value);
        }
        last_state_ = record.state;
        if (safeOutput(options_.output) && writeRecord(options_.output, record, static_cast<long>(getpid())))
            return true;
        fprintf(stderr, "nbt_gearbox: RAM record write failed for %s\n", options_.output);
        return false;
    }

    void summary(const Stats& s) {
        fprintf(stderr, "nbt_gearbox: asked=%u positive=%u pending=%u negative=%u timeout=%u median_ms=%d max_ms=%d\n",
                s.asked, s.positive, s.pending, s.negative, s.timeout, s.medianMs(), s.maxMs());
    }

private:
    static bool permit(void* self) { return !stopped && static_cast<Reader*>(self)->held(); }

    Options options_;
    tunnel::ReaderLock lock_;
    tunnel::Transport transport_;
    int last_state_;
    bool pending_logged_;
};

int usage() {
    fprintf(stderr, "usage: nbt_gearbox [--verbose] [--period MS] [--idle-exit S] [--control PATH] <ram file>\n");
    return 2;
}

}
}

int main(int argc, char** argv) {
    using namespace gearbox;
    Options options;
    if (!parse(argc, argv, options) || !safeOutput(options.output)) return usage();
    if (!installSignals() ||
        (options.verbose ? setvbuf(stdout, NULL, _IOLBF, 0) != 0 : !freopen("/dev/null", "w", stdout))) {
        fprintf(stderr, "nbt_gearbox: signal or log setup failed\n");
        return 2;
    }
    Reader reader(options);
    long long now_ms = tunnel::monotonicMs();
    Heartbeat heartbeat(options.control, now_ms);
    Session session(options, now_ms, reader);
    while (session.tick(now_ms, heartbeat.idleMs(now_ms), stopped != 0)) {
        usleep(20000);
        now_ms = tunnel::monotonicMs();
    }
    // a DSI worker may still be blocked when the process releases its lock
    _exit(session.outputFailed() ? 2 : 0);
}
