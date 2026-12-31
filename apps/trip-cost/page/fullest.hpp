// SPDX-License-Identifier: GPL-3.0-only
// how many litres a full tank holds, learned as the highest level the gauge has shown
#ifndef APPS_TRIP_COST_PAGE_FULLEST_HPP
#define APPS_TRIP_COST_PAGE_FULLEST_HPP
#include "apps/trip-cost/page/number_file.hpp"

namespace cost {
class Fullest {
public:
    // no tank of these cars that the Apps Manager lists is under 50 litres, so less says nothing about a full one
    enum { least = 45, most = 99, readings = 5 };

    Fullest() : litres_(0), kept_(0), lowest_(0), count_(0) {}

    int litres() const { return litres_; }

    void load(const char* path) {
        count_ = 0;
        const int kept = readNumber(path, least, most);
        if (kept > litres_) litres_ = kept_ = kept;
    }

    // a level counts once several readings in a row reach it; 0 for a reading without one
    void see(int level) {
        if (level < least || level <= litres_) {
            count_ = 0;
            return;
        }
        if (!count_ || level < lowest_) lowest_ = level;
        if (++count_ < readings) return;
        litres_ = lowest_;
        count_ = 0;
    }

    bool due() const { return litres_ != kept_; }

    // tried once: after a failed write the level still counts until the restart
    bool keep(const char* directory, const char* path, const char* temporary) {
        kept_ = litres_;
        return writeNumber(directory, path, temporary, litres_);
    }

private:
    int litres_, kept_, lowest_, count_;
};
}
#endif
