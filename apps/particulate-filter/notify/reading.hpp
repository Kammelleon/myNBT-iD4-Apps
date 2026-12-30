// SPDX-License-Identifier: GPL-3.0-only
// one set of answers for the detector from the reader's record, and which channels to ask next
#ifndef APPS_PARTICULATE_FILTER_NOTIFY_READING_HPP
#define APPS_PARTICULATE_FILTER_NOTIFY_READING_HPP
#include "apps/particulate-filter/filter/filter.hpp"
#include "apps/particulate-filter/notify/detector.hpp"
#include "apps/particulate-filter/notify/looks.hpp"
#include "platform/sport-page/cds.hpp"
#include "platform/sport-page/diagnostics.hpp"

namespace regeneration_notice {

// false for a message without an engine speed
inline bool engine_speed(const unsigned short* message, int& rpm) {
    char text[64] = {};
    const unsigned limit = message ? sizeof text - 1 : 0;
    for (unsigned i = 0; i < limit && message[i] && message[i] < 128; ++i) text[i] = char(message[i]);
    sport_page::Sample heard[5] = {};
    if (!sport_page::cds::accept(sport_page::rpm, text, heard, 1) || !heard[sport_page::rpm].stamp) return false;
    rpm = heard[sport_page::rpm].value;
    return true;
}

class Source {
public:
    Source() : refused_(0), since_(0) {}

    void use(const sport::ChannelScale* scales) {
        for (unsigned i = 0; i < particulate::file_lines; ++i) {
            scales_[i] = scales[i];
            if (!scales[i].present) refused_ |= 1u << i;
        }
    }

    void newLook(uint64_t now) { since_ = now; }

    // the request's older DID and the temperature are asked only after a refusal
    unsigned mask() const {
        unsigned mask = bit(particulate::state_bit);
        mask |= has(particulate::requested) ? bit(particulate::requested) : bit(particulate::requested_old);
        if (!has(particulate::state_bit)) mask |= bit(particulate::exhaust);
        return mask & ~refused_;
    }

    // true once every asked channel has answered since the last set
    bool take(uint64_t now, Reading& r, uint64_t& ms) {
        sport_page::DidRecord record;
        if (!record.readFile()) return false;
        refused_ |= record.refused;
        const unsigned asked = mask();
        ms = 0;
        for (unsigned i = 0; i < particulate::file_lines; ++i) {
            if (!(asked & (1u << i))) continue;
            if (record.stamp[i] < since_ || !record.stamp[i] || record.stamp[i] > now) return false;
            if (record.stamp[i] > ms) ms = record.stamp[i];
        }
        if (!ms) return false;
        since_ = ms + 1;
        const unsigned request = has(particulate::requested) ? particulate::requested : particulate::requested_old;
        r.running = has(particulate::state_bit) ? (record.raw[particulate::state_bit] & 1 ? yes : no) : refused;
        r.requested = has(request) ? (record.raw[request] ? yes : no) : refused;
        const unsigned t = particulate::exhaust;
        const bool read = (asked & bit(t)) && record.raw[t] != 0xFFFF;
        const double celsius = read ? sport::scaled(scales_[t], record.raw[t]) : 0;
        r.temperature_known = read && celsius > -50 && celsius <= 1200;
        r.temperature_c = r.temperature_known ? int(celsius) : 0;
        return true;
    }

private:
    static unsigned bit(unsigned i) { return 1u << i; }
    bool has(unsigned i) const { return !(refused_ & bit(i)); }

    unsigned refused_;
    uint64_t since_;
    sport::ChannelScale scales_[particulate::file_lines];
};
}
#endif
