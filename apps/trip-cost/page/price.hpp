// SPDX-License-Identifier: GPL-3.0-only
// the fuel price in cents per litre: set with the page's buttons, kept in the app's folder
#ifndef APPS_TRIP_COST_PAGE_PRICE_HPP
#define APPS_TRIP_COST_PAGE_PRICE_HPP
#include "apps/trip-cost/page/number_file.hpp"
#include <stdint.h>

namespace cost {
class Price {
public:
    // the same range as manager/src/nbt/price-setting.js; the first press starts from the usual price
    enum { lowest = 50, highest = 300, usual = 150, rest_ms = 500 };

    Price() : cents_(0), kept_(0), pressed_ms_(0) {}

    bool known() const { return cents_ != 0; }
    int cents() const { return cents_; }

    // a change that is not on the flash yet outlives the visit
    void load(const char* path) {
        if (cents_ != kept_) return;
        cents_ = kept_ = readNumber(path, lowest, highest);
    }

    void press(int step, uint64_t now_ms) {
        const int next = cents_ ? cents_ + step : int(usual);
        if (next < lowest || next > highest) return;
        cents_ = next;
        pressed_ms_ = now_ms;
    }

    // one write for a row of presses
    bool due(uint64_t now_ms) const { return cents_ != kept_ && now_ms - pressed_ms_ >= rest_ms; }

    // without a write the page goes back to the price that the next start will show
    bool keep(const char* directory, const char* path, const char* temporary) {
        const bool written = writeNumber(directory, path, temporary, cents_);
        if (written) kept_ = cents_;
        else cents_ = kept_;
        return written;
    }

private:
    int cents_, kept_;
    uint64_t pressed_ms_;
};
}
#endif
