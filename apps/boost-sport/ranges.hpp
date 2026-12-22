// SPDX-License-Identifier: GPL-3.0-only
// the supported display ranges and the images with their numbers, at the same ids in every design
#ifndef APPS_BOOST_SPORT_RANGES_HPP
#define APPS_BOOST_SPORT_RANGES_HPP

namespace sport_page {
enum { coolant_red = 117, oil_red = 150 };

struct Scales {
    unsigned rpm, nm, rpmLabel, nmLabel;  // the numbers in lb-ft come 8 ids after those in Nm

    bool select(unsigned r, unsigned t) {
        const unsigned limits[] = {500, 600, 640, 700, 750, 800, 900, 1000};
        if (r < 6000 || r > 9000 || r % 1000) return false;
        for (unsigned i = 0; i < 8; ++i) {
            if (limits[i] != t) continue;
            rpm = r;
            nm = t;
            rpmLabel = 55100 + (r - 6000) / 1000;
            nmLabel = 55104 + i;
            return true;
        }
        return false;
    }
};
}
#endif
