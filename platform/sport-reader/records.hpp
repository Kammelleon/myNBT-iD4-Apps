// SPDX-License-Identifier: GPL-3.0-only
// per-metric output and bounded diagnostics
#ifndef PLATFORM_SPORT_READER_RECORDS_HPP
#define PLATFORM_SPORT_READER_RECORDS_HPP

#include "platform/sport-reader/demand.hpp"
#include "platform/sport-reader/sport-reader.h"

namespace sport {

// kSilent and kHeadUnitRefused end a one-shot read whose control unit gave no answer
enum Status { kOk = 0, kUsage = 2, kLink = 3, kRegistry = 4, kExchange = 5, kLocal = 6, kLocked = 7, kSilent = 8,
              kHeadUnitRefused = 9 };
enum { kGapMs = 250, kReplyMs = 2000, kPendingMs = 5000 };

struct Event {
    unsigned index, id, raw, bytes, nrc;
    long long elapsed_ms;
    const char* error;
    Event() : index(0), id(0), raw(0), bytes(0), nrc(0), elapsed_ms(0), error(NULL) {}
};

struct Samples {
    long long time_ms[maxChannels];
    unsigned raw[maxChannels], refused;

    Samples() : time_ms(), raw(), refused(0) {}

    bool retain(unsigned mask) {
        bool changed = false;
        for (unsigned i = 0; i < channelCount; ++i) {
            if (!(mask & bit(i)) && time_ms[i]) {
                time_ms[i] = 0;
                raw[i] = 0;
                changed = true;
            }
        }
        return changed;
    }

    int format(char* data, size_t capacity) const {
        int used = snprintf(data, capacity, SPORT_DID_VERSION "%u", refused);
        if (used < 0 || size_t(used) >= capacity) return -1;
        for (unsigned i = 0; i < channelCount; ++i) {
            const int n = snprintf(data + used, capacity - used, " %lld %u", time_ms[i], raw[i]);
            if (n < 0 || size_t(n) >= capacity - used) return -1;
            used += n;
        }
        if (size_t(used + 2) > capacity) return -1;
        data[used++] = '\n';
        data[used] = 0;
        return used;
    }
};

class Diagnostics {
public:
    Diagnostics() : reported_(0) {}

    void log(FILE* stream, const Event& event, Status status) {
        if (status != kOk || event.error) {
            fprintf(stream, "nbt_sport status=%d did=%04X error=%s nrc=%02X\n",
                    int(status), event.id, event.error ? event.error : "unknown", event.nrc);
            return;
        }
        const unsigned flag = bit(event.index);
        if (!event.bytes || (reported_ & flag)) return;
        fprintf(stream, "nbt_sport did=%04X bytes=%u raw=%u reply_ms=%lld ecu=%02X\n",
                event.id, event.bytes, event.raw, event.elapsed_ms, channel(event.index).ecu);
        reported_ |= flag;
    }

private:
    unsigned reported_;
};

}

#endif
