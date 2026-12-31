// SPDX-License-Identifier: GPL-3.0-only
// the record nbt_switch leaves for the page
#ifndef APPS_MY_DASH_PAGE_OUTCOME_HPP
#define APPS_MY_DASH_PAGE_OUTCOME_HPP
#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

namespace dash {
// what nbt_switch left: "<id> <outcome>\n"; a record of another run counts as none
inline void readOutcome(const char* path, const char* id, char* outcome, size_t size) {
    char line[96];
    snprintf(outcome, size, "none");
    const int fd = open(path, O_RDONLY | O_NONBLOCK);
    if (fd < 0) return;
    const ssize_t used = read(fd, line, sizeof line - 1);
    close(fd);
    const size_t length = strlen(id);
    if (used <= 0 || line[used - 1] != '\n' || memchr(line, 0, used)) return;
    line[used - 1] = 0;
    if (strlen(line) > length && !strncmp(line, id, length) && line[length] == ' ')
        snprintf(outcome, size, "%s", line + length + 1);
}
}
#endif
