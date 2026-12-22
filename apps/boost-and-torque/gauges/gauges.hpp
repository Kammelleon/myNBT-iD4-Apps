// SPDX-License-Identifier: GPL-3.0-only
// blade and numeral images for the full and split dials
#ifndef APPS_BOOST_AND_TORQUE_GAUGES_HPP
#define APPS_BOOST_AND_TORQUE_GAUGES_HPP
#include "apps/boost-and-torque/readings.hpp"

namespace page_values {
struct Display : Readings<31, 90> {
    void pressure(unsigned first, unsigned base, bool psi) {
        const Dial& reading = dials[boost];
        for (unsigned i = 0; i < 7; ++i) at(first+i) = base+11;
        if (!reading.valid) {
            at(first+5) = base+32;
            return;
        }
        const bool negative = reading.value < 0;
        unsigned digits = negative ? -reading.value : reading.value;
        const unsigned cells = pressureCells(digits, psi) + negative;
        const unsigned end = first + (cells == 3 ? 7 : cells == 4 ? 4 : 3);
        const unsigned point = psi ? 1 : 2;
        for (unsigned i = 0; i < cells; ++i, digits /= 10) {
            const unsigned offset = i < point ? 22 : i == point ? 12 : 0;
            at(end-1-i) = base + (negative && i+1 == cells ? 10 : offset + digits%10);
        }
    }

    void moment(unsigned first, unsigned base) {
        const Dial& reading = dials[torque];
        const bool negative = reading.value < 0;
        unsigned digits = negative ? -reading.value : reading.value;
        const unsigned cells = negative + (digits >= 1000 ? 4 : digits >= 100 ? 3 : digits >= 10 ? 2 : 1);
        for (unsigned i = 0; i < 5; ++i) at(first+i) = base+11;
        if (!reading.valid || cells == 1) {
            at(first+4) = base + (reading.valid ? digits : 10);
        } else if (cells == 3) {
            // the two side digits are padded by half a cell to center an odd count
            at(first) = base+33 + (negative ? 10 : digits/100);
            at(first+4) = base + digits/10%10;
            at(first+2) = base+33 + digits%10;
        } else {
            const unsigned end = first + (cells == 4 ? 4 : 3);
            for (unsigned i = 0; i < cells; ++i, digits /= 10)
                at(end-1-i) = base + (negative && i+1 == cells ? 10 : digits%10);
        }
    }

    void render(const units::Choice& shown) {
        for (unsigned layout = 0; layout < 2; ++layout) {
            const unsigned first = 31+30*layout, base = 55000+120*layout;
            at(first) = base + shown.psi;
            at(first+1) = base+2 + shown.pound_feet;
            for (unsigned i = 0; i < dial_count; ++i)
                for (unsigned j = 0; j < sport_page::dial::sectors; ++j)
                    at(first+2+8*i+j) = sport_page::dial::image(base+4, j, dials[i].lit);
            moment(first+18, base+68);
            pressure(first+23, base+68, shown.psi);
        }
    }
};
}
#endif
