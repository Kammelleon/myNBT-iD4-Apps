// SPDX-License-Identifier: GPL-3.0-only
// numbers in two images, the last digits in one and what stands before them in the other; art/compact.py draws both
#ifndef APPS_MODO_SOVIETICO_DRAWN_COMPACT_HPP
#define APPS_MODO_SOVIETICO_DRAWN_COMPACT_HPP
#include "apps/modo-sovietico/health/health.h"
#include "platform/sport-page/images.hpp"

namespace sport_page {
template<unsigned first, unsigned last>
struct CompactSet : ImageSet<first, last> {
    // a set for whole numbers and hundredths: the last two digits, then what can stand before them
    enum { single = 100, minus_single = 110, no_digits = 120, dash, of_na };
    enum { nothing = 123, minus, n_of_na, point, minus_point = point + 10, minus_lead = point + 20 };
    enum { lead = point + 30, leads = 31 };
    // the signed set of the differences goes on with the same under a plus
    enum { plus_single = lead + leads, plus = plus_single + 10, plus_point, plus_lead = plus_point + 10 };
    // a set for the oil pressure: the last digit, then the whole bar with a point or the tens of a psi
    enum { tenth_dash = 10, tenth_nothing, tenth_point, most_bar = 15, tenth_tens = tenth_point + most_bar };

    void pair(unsigned model, unsigned digits, unsigned before) {
        this->at(model) = digits;
        this->at(model + 1) = before;
    }

    void missing(unsigned model, unsigned base, bool refused) {
        pair(model, base + (refused ? of_na : dash), base + (refused ? n_of_na : nothing));
    }

    // most: the highest number of hundreds the set has; a signed set has nine
    void whole(unsigned model, unsigned base, int value, bool valid, unsigned most, bool sign = false) {
        const unsigned n = value < 0 ? -value : value, hundreds = n / 100;
        const bool negative = value < 0;
        if (!valid || hundreds > (negative || sign ? 9 : most)) return missing(model, base, false);
        const unsigned alone = negative ? minus_single : sign ? plus_single : single;
        if (n < 10) return pair(model, base + alone + n, base + nothing);
        unsigned before = negative ? minus : sign ? plus : nothing;
        if (hundreds) before = (negative ? minus_lead : sign ? plus_lead : lead) + hundreds;
        pair(model, base + n % 100, base + before);
    }

    // two decimals below ten, then whole numbers
    void hundredths(unsigned model, unsigned base, int value, bool sign = false) {
        const unsigned n = value < 0 ? -value : value;
        if (n >= 1000) return whole(model, base, (value + (value < 0 ? -50 : 50)) / 100, true, leads - 1, sign);
        pair(model, base + n % 100, base + (value < 0 ? minus_point : sign ? plus_point : point) + n / 100);
    }

    // bar with a tenth or whole psi
    void pressure(unsigned model, unsigned base, int value, bool valid, bool psi) {
        if (!valid) return pair(model, base + tenth_dash, base + tenth_nothing);
        const unsigned tens = value / 10;
        unsigned before = tens ? tenth_tens + tens : tenth_nothing;
        if (!psi) before = tenth_point + (tens > most_bar ? most_bar : tens);
        pair(model, base + value % 10, base + before);
    }
};
}
#endif
