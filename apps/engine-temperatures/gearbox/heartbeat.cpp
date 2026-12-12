// SPDX-License-Identifier: GPL-3.0-only
// track touches across control file replacement and removal
#include "apps/engine-temperatures/gearbox/heartbeat.h"
#include <time.h>

namespace gearbox {

long long Heartbeat::idleMs(long long now_ms) {
    struct stat current;
    if (path_ && stat(path_, &current) == 0 &&
        (!seen_ || current.st_mtime != stamp_.st_mtime || current.st_ino != stamp_.st_ino ||
         current.st_dev != stamp_.st_dev)) {
        const time_t wall = time(NULL);
        const long long age_s = wall > current.st_mtime ? static_cast<long long>(wall) - current.st_mtime : 0;
        touched_ms_ = now_ms - age_s * 1000;
        stamp_ = current;
        seen_ = true;
    }
    return now_ms - touched_ms_;
}

}
