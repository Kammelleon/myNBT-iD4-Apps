// SPDX-License-Identifier: GPL-3.0-only
// Sport metric reader process
#include "platform/sport-reader/files.hpp"
#include "platform/sport-channels/sport-channels.hpp"
#include "platform/sport-reader/once.hpp"

namespace sport {
namespace {

volatile sig_atomic_t stopping = 0;

void stop(int) { stopping = 1; }

// MOST messages are printed on standard output: a page's reader drops them, a one-shot read passes them to stderr
bool setup(bool once) {
    struct sigaction action;
    memset(&action, 0, sizeof action);
    action.sa_handler = &stop;
    if (sigemptyset(&action.sa_mask) || sigaction(SIGTERM, &action, NULL) || sigaction(SIGINT, &action, NULL) ||
        signal(SIGPIPE, SIG_IGN) == SIG_ERR) return false;
    const int sink = once ? dup(STDERR_FILENO) : open("/dev/null", O_WRONLY);
    if (sink < 0) return false;
    const bool ok = dup2(sink, STDOUT_FILENO) >= 0;
    if (sink != STDOUT_FILENO) close(sink);
    // the process ends with _exit, which flushes nothing
    if (once) setvbuf(stdout, NULL, _IOLBF, 0);
    return ok;
}

// The tunnel cannot tell a late answer from the next program's, so the lock is kept while one may come.
// A signal does not shorten it.
void outlastAnswer() {
    const long long until_ms = nowMs() + kPendingMs;
    for (long long now_ms = nowMs(); now_ms >= 0 && now_ms < until_ms; now_ms = nowMs()) usleep(50000);
}

Status run(Transport& tunnel, bool& started) {
    long long wanted_ms = nowMs();
    if (wanted_ms < 0) return kLocal;
    Samples samples;
    Diagnostics diagnostics;
    bool active = false;
    while (!stopping) {
        const Demand state = demand();
        const long long now_ms = nowMs();
        const unsigned mask = state.at(now_ms);
        if (mask == kInvalid || now_ms < wanted_ms) {
            fprintf(stderr, "nbt_sport reader demand_invalid reason=%s\n", mask == kInvalid ? "record" : "clock");
            return kLocal;
        }
        const bool want = mask != kIdle;
        if (want) {
            wanted_ms = now_ms;
            if (!started && !tunnel.start(&stopping)) return kLink;
            started = true;
        } else if (active) {
            if (!clearSamples()) return kLocal;
        }
        const bool resumed = want && !active && samples.refused;
        active = want;
        if (started) {
            Event event;
            bool updated;
            const bool trimmed = samples.retain(mask);
            const Status status = tunnel.poll(mask, samples, updated, event);
            if (status != kOk || updated) diagnostics.log(stderr, event, status);
            if (status != kOk) return status;
            if (want && (resumed || trimmed || updated) && !publish(samples)) return kLocal;
        }
        if (!want && now_ms - wanted_ms >= kIdleMs) return kOk;
        // between reads the next one is due in up to 250 ms, so the demand is looked at every 50 ms
        const long long idle = want && started ? tunnel.idleMs() : 0;
        usleep(!want ? 25000 : idle > 50 ? 50000 : idle > 10 ? useconds_t(idle * 1000) : 10000);
    }
    return started && !tunnel.settle() ? kExchange : kOk;
}

}
}

int main(int argc, char** argv) {
    using namespace sport;
    const unsigned once = onceMask(argc, argv);
    if (argc != 1 && !once) return kUsage;
    // a one-shot record goes to the original standard output
    const int record = once ? dup(STDOUT_FILENO) : -1;
    if ((once && record < 0) || !setup(once != 0)) return kLocal;
    if (!(once ? lockReader() : waitForLock(&stopping))) {
        fprintf(stderr, "nbt_sport reader lock_failed reason=another_reader_or_io\n");
        return kLocked;
    }
    static Transport tunnel;
    const bool installed = loadTable(files.table);
    const char* source = installed ? "installed" : files.table ? "builtin" : "fixed";
    fprintf(stderr, "nbt_sport reader channels source=%s\n", source);
    Status status = kLocal;
    bool started = false;  // the tunnel's lock exists only after its start
    if (validTable() && clearSamples())
        status = once ? readOnce(tunnel, once, record, &stopping) : run(tunnel, started);
    // before the look at the last request, because the sender may still have one queued
    stopping = 1;
    if (!once && started && (status == kExchange || tunnel.unanswered())) outlastAnswer();
    if (!clearSamples()) status = kLocal;
    fprintf(stderr, "nbt_sport reader exit mode=%s code=%d reason=%s\n", once ? "once" : "page", int(status),
            statusName(status));
    // DSI retains callbacks until process exit
    _exit(status);
}
