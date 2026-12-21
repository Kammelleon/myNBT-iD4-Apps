// SPDX-License-Identifier: GPL-3.0-only
// images for one reading, shared across the full and split layouts
#ifndef APPS_BOOST_AND_TORQUE_BARS_HPP
#define APPS_BOOST_AND_TORQUE_BARS_HPP
#include "platform/sport-page/dial.hpp"
#include "platform/sport-page/images.hpp"

namespace bars {
inline unsigned backdrop(bool split, bool psi, bool pound_feet) {
    return 55000 + 4*split + psi + 2*pound_feet;
}

struct Row : sport_page::ImageSet<0, 20> {
    enum { sectors = sport_page::dial::sectors, digits = 2*sectors, count = digits+5 };

    Row() : sport_page::ImageSet<0, 20>() {}

    static unsigned first(unsigned row) { return 202 + row*count; }

    void track(unsigned step) {
        const unsigned lit = level(step, 40, sport_page::dial::count);
        for (unsigned i = 0; i < sectors; ++i) {
            ids[i] = sport_page::dial::image(55010, i, lit);
            ids[sectors+i] = sport_page::dial::image(55074, i, lit);
        }
    }

    void value(const char* text, bool torque, bool imperial) {
        unsigned used = 0;
        bool fraction = false;
        if (text[0] == '-' && text[1] == '-') text = "-";
        for (; *text && used < 4; ++text) {
            if (*text == '.') {
                fraction = true;
                continue;
            }
            const unsigned base = fraction ? 55162 : text[1] == '.' ? 55152 : 55140;
            ids[digits+used++] = *text == '-' ? 55150 : base + (*text-'0');
        }
        for (unsigned i = used; i < 4; ++i) ids[digits+i] = 55151;
        ids[count-1] = 55172 + 8*torque + 4*imperial + used-1;
    }
};
}
#endif
