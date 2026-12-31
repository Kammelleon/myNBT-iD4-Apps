// SPDX-License-Identifier: GPL-3.0-only
// select the installed digit, caption and bar images for each amount
#ifndef APPS_TRIP_COST_PAGE_MODELS_HPP
#define APPS_TRIP_COST_PAGE_MODELS_HPP
#include "apps/trip-cost/page/costs.hpp"
#include "platform/sport-page/images.hpp"

namespace cost {
// digits: 0 to 9, a dash and a blank, then the same digits and the blank behind a point
enum Images {
    digits_92 = 55001, digits_56 = 55024, digits_48 = 55047, digits_price = 55070, bar = 55093, bar_split = 55134,
    per_hundred = 55175, distance_unit = 55177, volume_unit = 55179, backdrop_split = 55183
};

struct Models : sport_page::ImageSet<32, 72> {
    Models(const Costs& c, int cents, const units::Choice& u) {
        euros(32, digits_92, 4, c.trip);
        tenths(38, digits_56, 2, c.now10);
        at(41) = at(46) = per_hundred + u.miles;
        const unsigned lit = level(c.now10, 200, 40);
        at(42) = bar + lit;
        at(72) = bar_split + lit;
        tenths(43, digits_48, 2, c.average10);
        number(47, digits_48, 5, c.distance, c.distance >= 0);
        at(52) = distance_unit + u.miles;
        tenths(53, digits_48, 4, c.used10);
        at(58) = volume_unit + Costs::gallons(u);
        euros(59, digits_56, 2, c.hour);
        euros(63, digits_56, 3, c.fill);
        euros(68, digits_price, 1, cents ? cents : -1);
        at(71) = backdrop_split;
    }

private:
    // the whole part from its last digit on, then the digit behind the point; too much shows as all nines
    void tenths(unsigned model, unsigned base, unsigned whole, int value) {
        value = most(value, whole, 10);
        number(model, base, whole, value / 10, value >= 0);
        at(model + whole) = base + 12 + (value < 0 ? 10 : value % 10);
    }
    void euros(unsigned model, unsigned base, unsigned whole, int cents) {
        cents = most(cents, whole, 100);
        tenths(model, base, whole, cents < 0 ? -1 : cents / 10);
        at(model + whole + 1) = base + (cents < 0 ? 11 : cents % 10);
    }
    static int most(int value, unsigned whole, int top) {
        while (whole--) top *= 10;
        return value < top ? value : top - 1;
    }
};
}
#endif
