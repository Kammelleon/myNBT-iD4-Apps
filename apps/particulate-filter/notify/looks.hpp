// SPDX-License-Identifier: GPL-3.0-only
// when the control unit is looked at: a short look, then a rest, only while the engine runs
#ifndef APPS_PARTICULATE_FILTER_NOTIFY_LOOKS_HPP
#define APPS_PARTICULATE_FILTER_NOTIFY_LOOKS_HPP
#include <stdint.h>

namespace regeneration_notice {

class Looks {
public:
    enum { look_ms = 12000, rest_ms = 20000 };

    Looks() : until_(0), next_(0) {}

    bool on(uint64_t now, bool engine_running) {
        if (!engine_running) {
            until_ = 0;
            return false;
        }
        if (until_ && now >= until_) done(now);
        if (!until_ && now >= next_) until_ = now + look_ms;
        return until_ != 0;
    }

    void done(uint64_t now) {
        until_ = 0;
        next_ = now + rest_ms;
    }

private:
    uint64_t until_, next_;
};
}
#endif
