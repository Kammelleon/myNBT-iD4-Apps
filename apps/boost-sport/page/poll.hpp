// SPDX-License-Identifier: GPL-3.0-only
// when to ask CDS for a value that sent no change event
#ifndef APPS_BOOST_SPORT_PAGE_POLL_HPP
#define APPS_BOOST_SPORT_PAGE_POLL_HPP
#include "apps/boost-sport/page/measurements.hpp"

namespace sport_page {
class Poll {
public:
    Poll() : asked_(0) {}

    bool due(uint64_t now, uint64_t received, unsigned quiet_ms) {
        const uint64_t latest = received > asked_ ? received : asked_;
        if (!now || recent(now, latest, quiet_ms)) return false;
        asked_ = now;
        return true;
    }

    void refresh() { asked_ = 0; }
private:
    uint64_t asked_;
};

struct Permission {
    uint64_t stamp;
    unsigned mask;

    bool narrow(const Sample* fields, uint64_t now) {
        const unsigned keep = recent(now, stamp, 500) ? mask & missing(fields, now) : 0;
        if (mask == keep) return false;
        mask = keep;
        return true;
    }

    int format(char* data, unsigned size) const {
        if (!mask || !stamp) return 0;
        return snprintf(data, size, "%llu 250 %u\n", (unsigned long long)stamp, mask);
    }
};
}
#endif
