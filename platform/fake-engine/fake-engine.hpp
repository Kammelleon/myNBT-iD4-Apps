// SPDX-License-Identifier: GPL-3.0-only
// a pretend engine control unit that refuses plain reads and answers only through its list, for host tests
#ifndef PLATFORM_FAKE_ENGINE_FAKE_ENGINE_HPP
#define PLATFORM_FAKE_ENGINE_FAKE_ENGINE_HPP

#include <map>
#include <stdint.h>
#include <vector>

namespace fake_engine {

struct Engine {
    std::map<unsigned, std::vector<uint8_t> > values;  // per DID
    std::vector<unsigned> list;                        // it grows until it is cleared
    unsigned most, requests, fills, ecu;
    bool clears_empty;

    Engine() : most(8), requests(0), fills(0), ecu(0x12), clears_empty(true) {}

    void word(unsigned did, unsigned value) {
        const uint8_t bytes[] = {uint8_t(value >> 8), uint8_t(value)};
        values[did].assign(bytes, bytes + sizeof bytes);
    }

    static std::vector<uint8_t> no(unsigned service, unsigned nrc) {
        const uint8_t bytes[] = {0x7F, uint8_t(service), uint8_t(nrc)};
        return std::vector<uint8_t>(bytes, bytes + sizeof bytes);
    }

    std::vector<uint8_t> uds(const std::vector<uint8_t>& q) {
        std::vector<uint8_t> out(q.begin(), q.begin() + (q[0] == 0x2C ? 4 : 3));
        out[0] += 0x40;
        if (q[0] == 0x2C && q[1] == 3) {
            if (list.empty() && !clears_empty) return no(0x2C, 0x31);
            list.clear();
        } else if (q[0] == 0x2C) {
            ++fills;
            if (list.size() + (q.size() - 4) / 4 > most) return no(0x2C, 0x31);
            for (unsigned i = 4; i < q.size(); i += 4)
                if (!values.count(q[i] << 8 | q[i + 1])) return no(0x2C, 0x31);
            for (unsigned i = 4; i < q.size(); i += 4) list.push_back(q[i] << 8 | q[i + 1]);
        } else {
            if (q[1] != 0xF3 || q[2] != 3 || list.empty()) return no(0x22, 0x31);
            for (unsigned i = 0; i < list.size(); ++i)
                out.insert(out.end(), values[list[i]].begin(), values[list[i]].end());
        }
        return out;
    }

    // the request and the answer as the head unit's tunnel carries them
    std::vector<uint8_t> answer(const std::vector<uint8_t>& request) {
        ++requests;
        const std::vector<uint8_t> body = uds(std::vector<uint8_t>(request.begin() + 9, request.end()));
        const uint8_t head[] = {0xF0, 0x63, 0x71, 1, 0x0F, 0x0B, uint8_t(ecu), 0, uint8_t(body.size())};
        std::vector<uint8_t> out(head, head + sizeof head);
        out.insert(out.end(), body.begin(), body.end());
        return out;
    }
};

}

#endif
