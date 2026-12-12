// SPDX-License-Identifier: GPL-3.0-only
#ifndef PLATFORM_IDRIVE_PAGE_RUNTIME_HPP
#define PLATFORM_IDRIVE_PAGE_RUNTIME_HPP
#include "platform/idrive/startup_guard.hpp"
#include <fcntl.h>
#include <stdint.h>
#include <stdio.h>
#include <time.h>
#include <unistd.h>

namespace page_runtime {
const off_t log_limit = 256 * 1024;

inline void log(const char* log_path, const char* message) {
    char buffer[160];
    const int length = snprintf(buffer, sizeof buffer, "%s\n", message);
    if (length <= 0 || unsigned(length) >= sizeof buffer) return;
    const int fd = open(log_path, O_WRONLY | O_CREAT | O_APPEND, 0644);
    if (fd >= 0) {
        if (lseek(fd, 0, SEEK_END) > log_limit) ftruncate(fd, 0);
        write(fd, buffer, length);
        close(fd);
    }
}

inline uint64_t now_ms() {
    timespec now = {0, 0};
    clock_gettime(CLOCK_MONOTONIC, &now);
    return uint64_t(now.tv_sec) * 1000 + unsigned(now.tv_nsec) / 1000000;
}
}
#endif
