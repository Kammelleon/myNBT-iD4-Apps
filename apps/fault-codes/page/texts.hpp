// SPDX-License-Identifier: GPL-3.0-only
// the title of a fault in a file of sorted lines: unit, code and title
#ifndef APPS_FAULT_CODES_PAGE_TEXTS_HPP
#define APPS_FAULT_CODES_PAGE_TEXTS_HPP
#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <sys/types.h>
#include <unistd.h>

namespace fault_page {
enum { key_bytes = 10, line_bytes = 512, title_bytes = 400 };

class Texts {
public:
    explicit Texts(const char* path) : path_(path) {}

    // false when the file has no line for the fault
    bool find(unsigned ecu, unsigned code, char* title, size_t size) const {
        char key[key_bytes + 1];
        snprintf(key, sizeof key, "%02X %06X ", ecu & 0xFF, code & 0xFFFFFF);
        const int fd = open(path_, O_RDONLY);
        if (fd < 0) return false;
        const bool found = search(fd, key, title, size);
        close(fd);
        return found;
    }

private:
    // the offset of the first line that starts at or after the given one
    static off_t lineStart(int fd, off_t at, off_t end) {
        char block[64];
        if (at == 0) return 0;
        for (off_t from = at - 1; from < end; from += sizeof block) {
            const ssize_t n = pread(fd, block, sizeof block, from);
            if (n <= 0) return end;
            const char* stop = static_cast<const char*>(memchr(block, '\n', n));
            if (stop) return from + (stop - block) + 1;
        }
        return end;
    }

    static bool search(int fd, const char* key, char* title, size_t size) {
        off_t low = 0, high = lseek(fd, 0, SEEK_END);
        const off_t end = high;
        while (low < high) {
            const off_t middle = (low + high) / 2, start = lineStart(fd, middle, end);
            if (start >= high) {
                high = middle;
                continue;
            }
            char line[line_bytes];
            const ssize_t n = pread(fd, line, sizeof line, start);
            const char* stop = n > key_bytes ? static_cast<const char*>(memchr(line, '\n', n)) : 0;
            if (!stop) return false;
            const int order = memcmp(line, key, key_bytes);
            if (order < 0) {
                low = start + (stop - line) + 1;
            } else if (order > 0) {
                high = middle;
            } else {
                const size_t length = stop - line - key_bytes;
                const size_t copied = length < size - 1 ? length : size - 1;
                memcpy(title, line + key_bytes, copied);
                title[copied] = 0;
                return true;
            }
        }
        return false;
    }

    const char* path_;
};
}
#endif
