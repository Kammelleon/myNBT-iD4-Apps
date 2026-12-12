// SPDX-License-Identifier: GPL-3.0-only
// control file activity on the monotonic idle clock
#ifndef NBT_GEARBOX_HEARTBEAT_H
#define NBT_GEARBOX_HEARTBEAT_H

#include <sys/stat.h>

namespace gearbox {

class Heartbeat {
public:
    Heartbeat(const char* path, long long start_ms)
        : path_(path), touched_ms_(start_ms), stamp_(), seen_(false) {}
    long long idleMs(long long now_ms);

private:
    const char* path_;
    long long touched_ms_;
    struct stat stamp_;
    bool seen_;
};

}
#endif
