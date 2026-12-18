// SPDX-License-Identifier: GPL-3.0-only
// the reader's fault record: its header and the polling of the file
#ifndef APPS_FAULT_CODES_PAGE_RECORD_HPP
#define APPS_FAULT_CODES_PAGE_RECORD_HPP
#include "apps/fault-codes/page/faults.hpp"
#include <fcntl.h>
#include <stdio.h>
#include <unistd.h>

namespace fault_page {
enum { poll_ms = 500, record_bytes = 1024 };

// the unit and fault lines of a record written since the visit began, or null
inline const char* body(const char* text, uint64_t since_ms) {
    unsigned long long ms;
    int end = 0;
    if (sscanf(text, "T2 %19llu\n%n", &ms, &end) < 1 || end == 0 || ms < since_ms) return 0;
    return text + end;
}

class Record {
public:
    Record() : since_ms_(0), last_ms_(0) {}

    uint64_t since_ms() const { return since_ms_; }

    // the reader starts after the first call, so an older record belongs to an earlier visit
    void poll(uint64_t ms, const char* path, Faults& faults) {
        if (!since_ms_) since_ms_ = ms;
        if (last_ms_ && ms - last_ms_ < poll_ms) return;
        last_ms_ = ms;
        char text[record_bytes];
        const int fd = open(path, O_RDONLY | O_NONBLOCK);
        if (fd < 0) return;
        const ssize_t size = read(fd, text, sizeof text - 1);
        close(fd);
        if (size <= 0) return;
        text[size] = 0;
        const char* lines = body(text, since_ms_);
        if (lines) faults.parse(lines);
    }

private:
    uint64_t since_ms_, last_ms_;
};
}
#endif
