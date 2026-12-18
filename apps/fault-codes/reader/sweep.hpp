// SPDX-License-Identifier: GPL-3.0-only
// ask each control unit for its faults and publish the list after every unit
#ifndef APPS_FAULT_CODES_READER_SWEEP_HPP
#define APPS_FAULT_CODES_READER_SWEEP_HPP

#include "apps/fault-codes/reader/clock.hpp"
#include "apps/fault-codes/reader/record.hpp"

namespace faults {

enum { kDone = 0, kLinkLost = 3, kNotWritten = 6 };

inline bool publish(const Record& record, const char* path) {
    char text[kRecordBytes];
    const size_t size = record.format(text, sizeof text, nowMs());
    return Record::publish(path, text, size);
}

// no unit could be asked: the page shows every unit as not answering instead of waiting
inline int giveUp(const unsigned* ecus, size_t count, const char* path) {
    Record record;
    for (size_t i = 0; i < count; ++i) record.unit(ecus[i], false);
    return publish(record, path) ? kDone : kNotWritten;
}

// a unit that refuses, stays silent or answers oddly is skipped and is marked as not answering; only a lost
// link ends the sweep, and the units it did not reach are marked the same way
template<class Ask> int sweep(Ask& ask, const unsigned* ecus, size_t count, const char* path, FILE* log) {
    Record record;
    for (size_t i = 0; i < count; ++i) {
        const Reply reply = ask(ecus[i]);
        if (reply.outcome == kLink) {
            fprintf(log, "ecu %02X: link lost\n", ecus[i]);
            for (size_t j = i; j < count; ++j) record.unit(ecus[j], false);
            publish(record, path);
            return kLinkLost;
        }
        if (reply.outcome != kList) {
            fprintf(log, "ecu %02X: no list (outcome %d, reason %02X)\n", ecus[i], (int)reply.outcome, reply.reason);
            record.unit(ecus[i], false);
        } else {
            record.unit(ecus[i], true);
            for (size_t f = 0; f < reply.faults.size() && record.add(ecus[i], reply.faults[f]); ++f) {}
            if (record.count() == kMaxFaults) fprintf(log, "ecu %02X: list full\n", ecus[i]);
            fprintf(log, "ecu %02X: %u faults\n", ecus[i], (unsigned)reply.faults.size());
        }
        if (!publish(record, path)) return kNotWritten;
    }
    return kDone;
}

}

#endif
