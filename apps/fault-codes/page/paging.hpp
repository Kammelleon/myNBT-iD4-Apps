// SPDX-License-Identifier: GPL-3.0-only
// unit page ranges and row status
#ifndef APPS_FAULT_CODES_PAGE_PAGING_HPP
#define APPS_FAULT_CODES_PAGE_PAGING_HPP

#include "apps/fault-codes/page/records.hpp"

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

inline const char* presence(unsigned status) {
    return status & 1 ? "Present" : "Not currently present";
}
}
#endif
