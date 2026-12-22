// SPDX-License-Identifier: GPL-3.0-only
// which installed image each sector of a blade dial or bar shows; panel/dial.py and band.py draw them in this order
#ifndef PLATFORM_SPORT_PAGE_DIAL_HPP
#define PLATFORM_SPORT_PAGE_DIAL_HPP

namespace sport_page {
namespace dial {
enum { sectors = 8, blades = 6, count = sectors * blades, states = blades + 2 };  // sectors of the large dial

// lit blades out of count, the last of them white
inline unsigned image(unsigned base, unsigned sector, unsigned lit) {
    const unsigned before = sector * blades;
    const unsigned own = lit <= before ? 0 : lit - before;
    return base + sector * states + (own > blades ? blades + 1 : own);
}
}
}
#endif
