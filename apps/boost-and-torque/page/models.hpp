// SPDX-License-Identifier: GPL-3.0-only
// installed blade and numeral images for both dials
#ifndef APPS_BOOST_AND_TORQUE_PAGE_MODELS_HPP
#define APPS_BOOST_AND_TORQUE_PAGE_MODELS_HPP
#include "platform/sport-page/dial.hpp"
#include "platform/sport-page/images.hpp"
#include "platform/sport-page/units.hpp"

namespace page_values {
enum DialId { boost, torque, dial_count };

struct Dial {
    int value;  // hundredths of a bar, tenths of a psi or whole torque units
    unsigned lit;
    bool valid;
};

struct Display : sport_page::ImageSet<31, 77> {
    enum { count = 77 - start + 1 };
    Dial dials[dial_count];

    void pressure(const Dial& reading, bool psi) {
        at(56) = reading.valid ? 55079 : 55078;
        for (unsigned model = 57; model <= 77; ++model) at(model) = 55079;
        if (!reading.valid) return;
        const bool negative = reading.value < 0;
        unsigned digits = negative ? -reading.value : reading.value;
        const unsigned cells = (psi && digits < 100 ? 2 : 3) + negative;
        // bar has two rows (3 or 4 characters), psi has three (2, 3 or 4); the point follows each row
        const unsigned first = psi ? (cells == 2 ? 66 : cells == 3 ? 69 : 73) : (cells == 3 ? 57 : 61);
        for (unsigned i = 0; i < cells; ++i, digits /= 10)
            at(first+i) = 55068 + (negative && i+1 == cells ? 10 : digits%10);
        at(first+cells) = 55080;
    }

    void render(const units::Choice& shown) {
        at(31) = 55000 + shown.psi;
        at(32) = 55002 + shown.pound_feet;
        for (unsigned i = 0; i < dial_count; ++i)
            for (unsigned j = 0; j < sport_page::dial::sectors; ++j)
                at(33+8*i+j) = sport_page::dial::image(55004, j, dials[i].lit);
        centered(49, 55068, 4, dials[torque].value, dials[torque].valid);
        pressure(dials[boost], shown.psi);
    }
};

struct Changes {
    bool images[Display::count];
};
}
#endif
