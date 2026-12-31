// SPDX-License-Identifier: GPL-3.0-only
// asks the engine unit which map is active, through a run of nbt_switch when the page opens
#ifndef APPS_MY_DASH_PAGE_MAP_LOOK_HPP
#define APPS_MY_DASH_PAGE_MAP_LOOK_HPP
#include "apps/my-dash/home.h"
#include "apps/my-dash/page/outcome.hpp"
#include "apps/my-dash/ram_files.h"
#include <stdint.h>
#include <stdio.h>
#include <string.h>

namespace dash {
class MapLook {
public:
    enum { unknown = -1, no_multimap = -2 };
    enum { tries = 2, again_ms = 20000, deadline_ms = 6000 };

    MapLook() { restart(0); }
    void restart(uint64_t due) {
        left_ = tries;
        due_ = due;
        runs_ = false;
    }
    bool runs() const { return runs_; }
    const char* const* task(uint64_t now) {
        if (runs_ || !left_ || now < due_) return 0;
        --left_;
        runs_ = true;
        starts(now);
        static const char* const fixed[] = {DASH_HOME "/nbt_switch", "look", "0"};
        for (unsigned i = 0; i < 3; ++i) args_[i] = fixed[i];
        args_[3] = until_;
        args_[4] = id_;
        args_[5] = 0;
        return args_;
    }
    void starts(uint64_t now) {
        snprintf(until_, sizeof until_, "%llu", static_cast<unsigned long long>(now + deadline_ms));
        snprintf(id_, sizeof id_, "%llu", static_cast<unsigned long long>(now));
    }
    // 0 to 3 or one of the two above
    int ended(uint64_t now, bool ran, char* outcome, size_t size) {
        runs_ = false;
        due_ = now + again_ms;
        if (ran) readOutcome(RAM3_DASH_OUTCOME, id_, outcome, size);
        else snprintf(outcome, size, "not-run");
        const bool none = !strcmp(outcome, "no-multimap");
        const bool read = !strncmp(outcome, "map-", 4) && outcome[4] >= '1' && outcome[4] <= '4' && !outcome[5];
        // another engine unit or tune stays what it is; a busy tunnel does not
        if (none || read || !strcmp(outcome, "not-readable")) left_ = 0;
        return none ? int(no_multimap) : read ? outcome[4] - '1' : int(unknown);
    }

private:
    unsigned left_;
    uint64_t due_;
    bool runs_;
    char until_[24], id_[24];
    const char* args_[6];
};
}
#endif
