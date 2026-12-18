// SPDX-License-Identifier: GPL-3.0-only
// the fault record the page reads: a header, one line per control unit asked and one line per fault
#ifndef APPS_FAULT_CODES_READER_RECORD_HPP
#define APPS_FAULT_CODES_READER_RECORD_HPP

#include "apps/fault-codes/reader/fault_codes.hpp"
#include <fcntl.h>
#include <stdio.h>
#include <unistd.h>

namespace faults {

// the page holds the same number of faults and reads the same number of bytes
enum { kMaxFaults = 64, kMaxUnits = 16, kRecordBytes = 1024 };

class Record {
public:
    Record() : count_(0), units_(0) {}

    // a control unit that was asked, and whether it gave a list; false when there is no room for it
    bool unit(unsigned ecu, bool answered) {
        if (units_ == kMaxUnits) return false;
        asked_[units_] = ecu;
        answered_[units_++] = answered;
        return true;
    }

    // false when the list is full
    bool add(unsigned ecu, const Fault& fault) {
        if (count_ == kMaxFaults) return false;
        ecus_[count_] = ecu;
        items_[count_++] = fault;
        return true;
    }

    // the size of the text, or 0 when it does not fit
    size_t format(char* out, size_t size, long long ms) const {
        int n = snprintf(out, size, "T2 %llu\n", (unsigned long long)ms);
        for (unsigned i = 0; i < units_ && n > 0 && (size_t)n < size; ++i)
            n += snprintf(out + n, size - n, "U %02X %c\n", asked_[i], answered_[i] ? 'A' : 'N');
        for (unsigned i = 0; i < count_ && n > 0 && (size_t)n < size; ++i)
            n += snprintf(out + n, size - n, "%02X %06X %02X\n", ecus_[i], items_[i].code, items_[i].state);
        return n > 0 && (size_t)n < size ? n : 0;
    }

    static bool publish(const char* path, const char* text, size_t size) {
        char temporary[96];
        if (!size || snprintf(temporary, sizeof temporary, "%s.new", path) >= (int)sizeof temporary) return false;
        const int fd = open(temporary, O_WRONLY | O_CREAT | O_TRUNC, 0644);
        if (fd < 0) return false;
        const bool written = write(fd, text, size) == (ssize_t)size;
        return close(fd) == 0 && written && rename(temporary, path) == 0;
    }

    unsigned count() const { return count_; }

private:
    unsigned ecus_[kMaxFaults];
    Fault items_[kMaxFaults];
    unsigned count_;
    unsigned asked_[kMaxUnits];
    bool answered_[kMaxUnits];
    unsigned units_;
};

}

#endif
