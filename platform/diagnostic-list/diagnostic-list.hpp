// SPDX-License-Identifier: GPL-3.0-only
// values a control unit gives only through its temporary list F303: cleared, filled and read for every reading
#ifndef PLATFORM_DIAGNOSTIC_LIST_DIAGNOSTIC_LIST_HPP
#define PLATFORM_DIAGNOSTIC_LIST_DIAGNOSTIC_LIST_HPP

#include <stddef.h>
#include <stdint.h>
#include <vector>

namespace diagnostic_list {

// two is the most that a car has been seen to answer
enum { max_sources = 2 };
enum Step { clear_list, fill_list, read_list };
enum Answer { foreign, pending, refused, accepted };

struct Source {
    unsigned did, bytes;
};

// Refusals that will not change during a visit. The others, such as busy or wrong conditions, pass.
inline bool lasting(unsigned nrc) {
    return nrc == 0x11 || nrc == 0x12 || nrc == 0x13 || nrc == 0x14 || nrc == 0x31 || nrc == 0x33;
}

// the head unit's diagnostic tunnel: routine 0F0B with the control unit and the length of the request
inline std::vector<uint8_t> tunnelled(unsigned ecu, const std::vector<uint8_t>& uds) {
    const uint8_t head[] = {0x63, 0xF0, 0x31, 0x01, 0x0F, 0x0B, uint8_t(ecu), uint8_t(uds.size() >> 8),
                            uint8_t(uds.size())};
    std::vector<uint8_t> out(head, head + sizeof head);
    out.insert(out.end(), uds.begin(), uds.end());
    return out;
}

struct List {
    Source sources[max_sources];
    unsigned count;
    Step step;

    List() : sources(), count(0), step(clear_list) {}

    void add(unsigned did, unsigned bytes) {
        const Source source = {did, bytes};
        if (count < max_sources) sources[count++] = source;
    }

    std::vector<uint8_t> request() const {
        const uint8_t service[] = {0x2C, uint8_t(step == clear_list ? 3 : 1), 0xF3, 0x03};
        const uint8_t read[] = {0x22, 0xF3, 0x03};
        if (step == read_list) return std::vector<uint8_t>(read, read + sizeof read);
        std::vector<uint8_t> out(service, service + sizeof service);
        for (unsigned i = 0; step == fill_list && i < count; ++i) {
            const uint8_t source[] = {uint8_t(sources[i].did >> 8), uint8_t(sources[i].did), 1,
                                      uint8_t(sources[i].bytes)};
            out.insert(out.end(), source, source + sizeof source);
        }
        return out;
    }

    // Does the answer belong to this step? raw takes the values in the order of the sources. A list that another
    // program filled in between has another length, and an old one that was not cleared makes the reply longer.
    Answer answer(const uint8_t* uds, size_t size, unsigned (&raw)[max_sources], unsigned& nrc) const {
        const std::vector<uint8_t> asked = request();
        nrc = 0;
        if (size == 3 && uds[0] == 0x7F && uds[1] == asked[0]) {
            nrc = uds[2];
            if (nrc == 0x78) return pending;
            // an empty list may refuse to be cleared, but a busy unit has not looked at it
            return step == clear_list && nrc != 0x21 && nrc != 0x22 ? accepted : refused;
        }
        const size_t echo = step == read_list ? 3 : 4;
        size_t width = 0;
        for (unsigned i = 0; step == read_list && i < count; ++i) width += sources[i].bytes;
        if (size != echo + width || uds[0] != asked[0] + 0x40) return foreign;
        for (size_t i = 1; i < echo; ++i)
            if (uds[i] != asked[i]) return foreign;
        const uint8_t* next = uds + echo;
        for (unsigned i = 0; step == read_list && i < count; ++i) {
            raw[i] = 0;
            for (unsigned j = 0; j < sources[i].bytes; ++j) raw[i] = (raw[i] << 8) | *next++;
        }
        return accepted;
    }
};

}

#endif
