// SPDX-License-Identifier: GPL-3.0-only
// select the installed digit, caption and bar images for each reading
#ifndef APPS_TRIP_AND_FUEL_PAGE_MODELS_HPP
#define APPS_TRIP_AND_FUEL_PAGE_MODELS_HPP
#include "apps/trip-and-fuel/page/values.hpp"
#include "platform/sport-page/images.hpp"

namespace trip {
struct Models : sport_page::ImageSet<32, 70> {
    enum { size = 70 - start + 1 };

    void decimal(unsigned model, unsigned base, unsigned cells, int value, bool valid) {
        number(model, base, cells, value / 10, valid);
        if (valid && value < 0 && value > -10) at(model+1) = base+10;
        at(model+cells) = base+12 + (valid ? (value < 0 ? -value : value) % 10 : 10);
    }

    Models(const Values& v, const SportData& data) {
        const int rate = v.counter.tenths(data);
        const bool moving = (data.valid & SPORT_KMH) && data.kmh >= 5;
        const bool compare = moving && rate >= 0 && v.consumption10.stamp;
        decimal(32, 55001, 3, rate, rate >= 0);
        at(36) = moving ? 55108 : 55109;
        at(37) = !compare || rate == v.consumption10.value ? 55105 : rate > v.consumption10.value ? 55107 : 55106;
        const unsigned lit = level(rate, 200, 40);
        const unsigned blue = compare ? level(v.consumption10.value, 200, 40) : 0;
        // each fill level has one image for each possible blue prefix, including zero
        at(38) = 55154 + lit * (lit+1) / 2 + (blue < lit ? blue : lit);
        number(39, 55001, 4, v.range.value, v.range.stamp);
        const bool reserve = v.reserve.stamp && v.reserve.value;
        number(43, 55093, 3, v.tank.value, v.tank.stamp);
        if (reserve) for (unsigned i = 43; i <= 45; ++i) at(i) = 55104;
        at(46) = reserve ? 55112 : 55111;
        at(47) = 55113 + level(v.tank.value, 80, 40);
        decimal(48, 55024, 2, v.consumption10.value, v.consumption10.stamp);
        number(51, 55024, 3, (v.kmh10.value+5)/10, v.kmh10.stamp);
        number(54, 55024, 6, v.odometer.value, v.odometer.stamp);
        const bool cold = v.exterior10.stamp && v.exterior10.value <= 30;
        decimal(60, cold ? 55070 : 55047, 3, v.exterior10.value, v.exterior10.stamp);
        number(64, 55047, 3, v.percent.value, v.percent.stamp);
        decimal(67, 55047, 3, v.interior10.value, v.interior10.stamp);
    }
};
}
#endif
