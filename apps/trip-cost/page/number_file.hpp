// SPDX-License-Identifier: GPL-3.0-only
// one whole number in the app's folder, as the Apps Manager writes it
#ifndef APPS_TRIP_COST_PAGE_NUMBER_FILE_HPP
#define APPS_TRIP_COST_PAGE_NUMBER_FILE_HPP
#include <fcntl.h>
#include <stdio.h>
#include <unistd.h>

namespace cost {
// 0 for a file that is missing, damaged or outside the limits
inline int readNumber(const char* path, int lowest, int highest) {
    FILE* file = fopen(path, "r");
    if (!file) return 0;
    int number = 0;
    char end = '\n';
    const int fields = fscanf(file, "%3d%c", &number, &end);
    fclose(file);
    return fields > 0 && end == '\n' && number >= lowest && number <= highest ? number : 0;
}

inline bool writeNumber(const char* directory, const char* path, const char* temporary, int number) {
    char text[16];
    const int length = snprintf(text, sizeof text, "%d\n", number);
    unlink(temporary);
    const int fd = open(temporary, O_WRONLY | O_CREAT | O_TRUNC, 0644);
    if (fd < 0) return false;
    const bool written = write(fd, text, length) == length && fsync(fd) == 0;
    if (close(fd) != 0 || !written || rename(temporary, path) != 0) {
        unlink(temporary);
        return false;
    }
    const int folder = open(directory, O_RDONLY);
    if (folder >= 0) {
        fsync(folder);
        close(folder);
    }
    return true;
}
}
#endif
