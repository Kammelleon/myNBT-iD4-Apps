// SPDX-License-Identifier: GPL-3.0-only
// bounded RAM record and atomic replacement
#include "apps/engine-temperatures/gearbox/gearbox.h"
#include <stdio.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string>

namespace gearbox {

const char* stateName(State state) {
    switch (state) {
        case Waiting: return "waiting";
        case Value: return "value";
        case Stale: return "stale";
        case Invalid: return "invalid";
        case Unavailable: return "unavailable";
    }
    return "unavailable";
}

bool writeRecord(const char* path, const Record& record, long pid) {
    char value[24] = {}, raw[8] = "-";
    if (record.state == Value || record.state == Stale)
        snprintf(value, sizeof value, "celsius=%d\n", record.celsius);
    if (record.raw >= 0) snprintf(raw, sizeof raw, "%04X", unsigned(record.raw) & 0xFFFF);
    char text[160];
    const int size = snprintf(text, sizeof text, "nbt-gearbox 1\nstate=%s\n%sraw=%s\nage_ms=%lld\nreason=%s\npid=%ld\n",
                              stateName(record.state), value, raw, record.age_ms, record.reason, pid);
    if (size < 0 || size >= int(sizeof text)) return false;

    std::string pattern(path);
    pattern += ".XXXXXX";
    const int fd = mkstemp(&pattern[0]);
    if (fd < 0) return false;
    FILE* out = fchmod(fd, 0644) == 0 ? fdopen(fd, "w") : NULL;
    bool written = false;
    if (out) {
        written = fwrite(text, 1, size, out) == size_t(size);
        written = fclose(out) == 0 && written;
    } else {
        close(fd);
    }
    if (written && rename(pattern.c_str(), path) == 0) return true;
    unlink(pattern.c_str());
    return false;
}

}
