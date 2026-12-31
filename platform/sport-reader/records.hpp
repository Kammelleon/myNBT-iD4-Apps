// SPDX-License-Identifier: GPL-3.0-only
// per-metric output and bounded diagnostics
#ifndef PLATFORM_SPORT_READER_RECORDS_HPP
#define PLATFORM_SPORT_READER_RECORDS_HPP

#include "platform/sport-reader/demand.hpp"
#include "platform/sport-reader/sport-reader.h"
#include "platform/sport-reader/nrc.hpp"
#include <time.h>

namespace sport {

enum Status { kOk = 0, kUsage = 2, kLink = 3, kRegistry = 4, kExchange = 5, kLocal = 6, kLocked = 7, kSilent = 8,
              kHeadUnitRefused = 9, kSubnetNoResponse = 10 };
// the rest between an answer and the next question; an app's build can shorten it
#ifndef SPORT_READER_GAP_MS
#define SPORT_READER_GAP_MS 250
#endif
enum { kGapMs = SPORT_READER_GAP_MS, kReplyMs = 2000, kPendingMs = 5000 };

struct Event {
    unsigned index, id, raw, bytes, nrc;
    unsigned step;                // of the temporary list, 0 for a direct read
    unsigned partner, partner_raw;  // the second channel of a list and its value; the same index when there is none
    long long elapsed_ms;
    const char* error;
    explicit Event(unsigned first = 0, unsigned last = 0)
        : index(first), id(channel(first).did), raw(0), bytes(0), nrc(0), step(0), partner(last), partner_raw(0),
          elapsed_ms(0), error(NULL) {}
};

struct Samples {
    long long time_ms[maxChannels];
    unsigned raw[maxChannels], refused;

    Samples() : time_ms(), raw(), refused(0) {}

    void set(unsigned i, long long ms, unsigned value) {
        time_ms[i] = ms;
        raw[i] = value;
    }

    void refuse(unsigned mask) {
        refused = mask;
        retain(~mask);
    }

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
    Diagnostics() : reported_(0), silent_(0) {}

    void log(FILE* stream, const Event& event, Status status) {
        const unsigned ecu = channel(event.index).ecu;
        const bool pair = event.partner != event.index;
        if (status == kOk && event.error && event.nrc && !strcmp(event.error, "ecu-nrc")) {
            // the control unit refused: one value stops for this reader, two of a list are asked one by one
            stamp(stream);
            fprintf(stream, "diag refused ecu=%02X did=%04X nrc=%02X name=%s elapsed_ms=%lld action=%s", ecu,
                    event.id, event.nrc, nrcName(event.nrc), event.elapsed_ms,
                    pair ? "read_alone" : passing(event.nrc) ? "ask_again" : "disable_channel");
            finish(stream, event);
            return;
        }
        if (status != kOk || event.error) {
            // a reading that stays lost is told once, and once more after it came back
            const bool told = status == kOk && (silent_ & bit(event.index));
            silent_ |= bit(event.index);
            reported_ &= ~bit(event.index);
            if (told) return;
            stamp(stream);
            fprintf(stream, "diag failed status=%s ecu=%02X did=%04X reason=%s nrc=%02X name=%s "
                    "elapsed_ms=%lld", status == kOk ? "lost" : statusName(status), ecu, event.id,
                    event.error ? event.error : "unknown",
                    event.nrc, event.nrc ? nrcName(event.nrc) : "na", event.elapsed_ms);
            finish(stream, event);
            return;
        }
        if (event.bytes) first(stream, event, event.index, event.raw);
        if (event.bytes && pair) first(stream, event, event.partner, event.partner_raw);
    }

private:
    void first(FILE* stream, const Event& event, unsigned index, unsigned raw) {
        if (reported_ & bit(index)) return;
        reported_ |= bit(index);
        silent_ &= ~bit(index);
        const Channel& c = channel(index);
        stamp(stream);
        fprintf(stream, "diag reply ecu=%02X did=%04X bytes=%u raw=%u elapsed_ms=%lld first=yes", c.ecu, c.did,
                index == event.index ? event.bytes : c.bytes, raw, event.elapsed_ms);
        finish(stream, event);
    }

    // how far a read through the temporary list came and what was read together
    static void finish(FILE* stream, const Event& event) {
        if (event.step) fprintf(stream, " list_step=%u", event.step);
        if (event.step && event.partner != event.index) fprintf(stream, " with=%04X", channel(event.partner).did);
        fputc('\n', stream);
    }

    // the collector stamps a reader line when it takes it in, up to five seconds late, so each line carries the
    // moment it happened on the page's clock
    static void stamp(FILE* stream) {
        struct timespec now;
        if (clock_gettime(CLOCK_MONOTONIC, &now)) now.tv_sec = now.tv_nsec = 0;
        fprintf(stream, "nbt_sport at=%ld.%03ld ", long(now.tv_sec), long(now.tv_nsec / 1000000));
    }

    unsigned reported_, silent_;
};

}

#endif
