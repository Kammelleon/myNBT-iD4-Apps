// SPDX-License-Identifier: GPL-3.0-only
// pressure and torque in the displayed units and on the physical scales
#ifndef APPS_BOOST_AND_TORQUE_READINGS_HPP
#define APPS_BOOST_AND_TORQUE_READINGS_HPP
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

template<unsigned first, unsigned last> struct Readings : sport_page::ImageSet<first, last> {
    enum { count = last - first + 1 };
    Dial dials[dial_count];

    static unsigned pressureCells(unsigned magnitude, bool psi) { return psi && magnitude < 100 ? 2 : 3; }
};
}
#endif
