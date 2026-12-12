// SPDX-License-Identifier: GPL-3.0-only
// One stable delegate per property until its asynchronous reply arrives.
#ifndef APPS_BOOST_SPORT_PAGE_POLL_HPP
#define APPS_BOOST_SPORT_PAGE_POLL_HPP
#include "apps/boost-sport/page/measurements.hpp"

namespace sport_page {
class Poll {
public:
    Poll() : sent_(0), last_(0), session_(0) {}

    bool begin(uint64_t now, unsigned session, unsigned interval_ms) {
        if (sent_ || !now || (session == session_ && recent(now, last_, interval_ms))) return false;
        last_ = sent_ = now;
        session_ = session;
        return true;
    }

    void refresh() { last_ = 0; }

    uint64_t finish(uint64_t now, unsigned session) {
        const uint64_t stamp = session == session_ && recent(now, sent_, 1500) ? sent_ : 0;
        sent_ = 0;
        return stamp;
    }
private:
    uint64_t sent_, last_;
    unsigned session_;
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
