// SPDX-License-Identifier: GPL-3.0-only
// select the blade sectors, digits and units for both widths of the Boost page
#ifndef APPS_BOOST_AND_TORQUE_BARS_HPP
#define APPS_BOOST_AND_TORQUE_BARS_HPP
#include "apps/boost-and-torque/readings.hpp"

namespace page_values {
struct Display : Readings<31, 74> {
    void pressure(const Dial& reading, bool psi) {
        const bool negative = reading.value < 0;
        unsigned n = negative ? -reading.value : reading.value;
        const unsigned cells = reading.valid ? pressureCells(n, psi) + negative : 1;
        for (unsigned i = 0; i < 4; ++i) {
            const unsigned point = psi ? 1 : 2;
            const unsigned base = i < point ? 55162 : i == point ? 55152 : 55140;
            const bool minus = !reading.valid || (negative && i+1 == cells);
            at(49 + (i < cells ? cells-1-i : i)) = i >= cells ? 55151 : minus ? 55150 : base + n%10;
            n /= 10;
        }
        at(53) = 55172 + 4*psi + cells-1;
    }

    void render(const units::Choice& shown) {
        at(31) = 55000 + shown.psi + 2*shown.pound_feet;
        at(32) = at(31) + 4;
        for (unsigned row = 0; row < dial_count; ++row) {
            for (unsigned j = 0; j < sport_page::dial::sectors; ++j) {
                at(33+21*row+j) = sport_page::dial::image(55010, j, dials[row].lit);
                at(41+21*row+j) = sport_page::dial::image(55074, j, dials[row].lit);
            }
        }
        pressure(dials[boost], shown.psi);
        number(70, 55140, 4, dials[torque].value, dials[torque].valid, 74);
        at(74) += 55180 + 4*shown.pound_feet - 55152;
    }
};
}
#endif
