// SPDX-License-Identifier: GPL-3.0-only
// session state shared by the reader loop and host tests
#ifndef NBT_GEARBOX_SESSION_H
#define NBT_GEARBOX_SESSION_H

#include "apps/engine-temperatures/gearbox/gearbox.h"

namespace gearbox {

class Session {
public:
    Session(const Options& options, long long start_ms, Ports& ports);
    bool tick(long long now_ms, long long idle_ms, bool stopped);
    bool outputFailed() const { return output_failed_; }

private:
    enum Phase { Acquiring, Registering, Scheduled, Reading, Finished };

    void acquire(long long now_ms);
    void ask(long long now_ms);
    void accept(const tunnel::Reply& reply, long long now_ms);
    void fail(long long now_ms, const char* reason, int raw = -1);
    void finish(long long now_ms, const char* reason, int raw = -1);
    void publish(State state, long long now_ms, const char* reason, int raw = -1);

    Ports& ports_;
    const int period_ms_;
    const long long idle_ms_;
    Phase phase_;
    long long due_ms_, summary_ms_, value_ms_;
    int last_raw_, failures_;
    unsigned seen_pending_;
    bool probed_, output_failed_;
    Stats stats_;
};

}
#endif
