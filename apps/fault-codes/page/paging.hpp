// SPDX-License-Identifier: GPL-3.0-only
// unit page ranges and row status
#ifndef APPS_FAULT_CODES_PAGE_PAGING_HPP
#define APPS_FAULT_CODES_PAGE_PAGING_HPP

#include "apps/fault-codes/page/records.hpp"
#include <string.h>

namespace faults {
enum { page_size = 15, page_count = (fault_limit + page_size - 1) / page_size };

struct Range {
    unsigned first, last;
    bool more;
};

inline Range range(unsigned page, unsigned count) {
    if (count > fault_limit) count = fault_limit;
    if (page >= page_count || page * page_size >= count) {
        const Range empty = {count, count, false};
        return empty;
    }
    const unsigned first = page * page_size;
    const unsigned next = first + page_size;
    const Range rows = {first, count < next ? count : next, next < count};
    return rows;
}

inline const char* wrap(const char* source, char (&text)[56], unsigned rows_left) {
    const size_t length = strlen(source);
    const size_t width = 36;
    const size_t capacity = sizeof text - 1;
    size_t count = length < capacity ? length : capacity;
    if (rows_left && length > width) {
        const size_t average = (length + rows_left) / (rows_left + 1);
        if (average < count) count = average > width ? average : width;
        size_t space = count;
        while (space && source[space] != ' ') --space;
        if (space && length - space <= rows_left * capacity) count = space;
    }
    memcpy(text, source, count);
    text[count] = 0;
    source += count;
    while (*source == ' ') ++source;
    return source;
}

inline const char* presence(unsigned status) {
    return status & 1 ? "Present" : "Not currently present";
}
}
#endif
