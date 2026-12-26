// SPDX-License-Identifier: GPL-3.0-only
// channel table and tunneled ReadDataByIdentifier frames
#ifndef PLATFORM_SPORT_READER_METRICS_HPP
#define PLATFORM_SPORT_READER_METRICS_HPP

#include "platform/sport-reader/sport-reader.h"
#include <stddef.h>
#include <stdint.h>
#include <vector>

namespace sport {

enum Result { kBad, kPending, kRefused, kValue };

// a zero control unit and DID marks a channel the car lacks; it is never asked
inline bool validTable(const Channel* table, unsigned count) {
    if (!count || count > maxChannels) return false;
    for (unsigned i = 0; i < count; ++i) {
        const Channel& c = table[i];
        if (!c.ecu && !c.did) continue;
        // zero accepts any width from one to four bytes, for identification reads
        if (c.ecu > 255 || c.did > 65535 || c.bytes > 4) return false;
        for (unsigned j = 0; j < i; ++j)
            if (table[j].ecu == c.ecu && table[j].did == c.did) return false;
    }
    return true;
}

inline bool validTable() {
    return channelsLoaded() ? validTable(loadedChannels(), channelCount) : validTable(channels, channelCount);
}

inline std::vector<uint8_t> request(unsigned index) {
    if (index >= channelCount || (!channel(index).ecu && !channel(index).did)) return std::vector<uint8_t>();
    const Channel& c = channel(index);
    const unsigned id = c.did;
    const uint8_t bytes[] = {0x63, 0xF0, 0x31, 0x01, 0x0F, 0x0B, uint8_t(c.ecu), 0, 3,
                             0x22, uint8_t(id >> 8), uint8_t(id)};
    return std::vector<uint8_t>(bytes, bytes + sizeof bytes);
}

inline unsigned be16(const uint8_t* p) { return (unsigned(p[0]) << 8) | p[1]; }

struct Reading {
    unsigned raw, nrc, bytes;
    Reading() : raw(0), nrc(0), bytes(0) {}
};

inline Result negativeReply(unsigned code, Reading& out) {
    out.nrc = code;
    return code == 0x78 ? kPending : kRefused;
}

// kValue when the tunnel carries an answer of the control unit, which uds then points to
inline Result unwrap(unsigned ecu, const uint8_t* p, size_t size, const uint8_t*& uds, unsigned& count, Reading& out) {
    out = Reading();
    if (!p || size < 5 || be16(p) != 0xF063) return kBad;
    if (size == 5 && p[2] == 0x7F && p[3] == 0x31) return negativeReply(p[4], out);
    if (size < 12 || p[2] != 0x71 || p[3] != 1 || be16(p + 4) != 0x0F0B || p[6] != ecu) return kBad;
    count = be16(p + 7);
    uds = p + 9;
    return size - 9 == count ? kValue : kBad;
}

inline Result decode(unsigned index, const uint8_t* p, size_t size, Reading& out) {
    const uint8_t* uds = NULL;
    unsigned count = 0;
    if (index >= channelCount) return kBad;
    const Result reply = unwrap(channel(index).ecu, p, size, uds, count, out);
    if (reply != kValue) return reply;
    if (count == 3 && uds[0] == 0x7F && uds[1] == 0x22) return negativeReply(uds[2], out);
    const unsigned width = count - 3, wanted = channel(index).bytes, place = blockPlace(index);
    if (place) {
        if (count < 2 + place + wanted || uds[0] != 0x62 || be16(uds + 1) != channel(index).did) return kBad;
        for (unsigned i = 0; i < wanted; ++i) out.raw = (out.raw << 8) | uds[2 + place + i];
        out.bytes = wanted;
        return kValue;
    }
    if (width < 1 || width > 4 || (wanted && width != wanted)) return kBad;
    if (uds[0] != 0x62 || be16(uds + 1) != channel(index).did) return kBad;
    for (unsigned i = 0; i < width; ++i) out.raw = (out.raw << 8) | uds[3 + i];
    out.bytes = width;
    return kValue;
}

}

#endif
