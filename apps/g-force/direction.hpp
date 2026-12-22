// SPDX-License-Identifier: GPL-3.0-only
// direction and strength of the pull, shared by the rings of the G-Force styles
#ifndef APPS_G_FORCE_DIRECTION_HPP
#define APPS_G_FORCE_DIRECTION_HPP
#include <stdlib.h>

namespace sport_page {
namespace compass {
// tangent of each half step from zero to 45 degrees, scaled by 10000
inline int direction(int x, int y) {
    const int boundaries[] = {437, 1317, 2217, 3153, 4142, 5206, 6371, 7673, 9163};
    const int a = abs(x), b = abs(y);
    int blade = 0;
    while (blade < 9 && (a < b ? a : b)*10000 > (a < b ? b : a)*boundaries[blade]) ++blade;
    if (b > a) blade = 18 - blade;
    if (x < 0) blade = 36 - blade;
    return y < 0 ? (72 - blade) % 72 : blade;
}

// keep the direction beyond the 1.20 g edge without a dependency on libm
inline int scale(int x, int y) {
    int low = 1200, high = 2829;
    const int squared = x*x + y*y;
    if (squared <= low*low) return low;
    while (low+1 < high) {
        const int mid = (low+high)/2;
        if (mid*mid < squared) low = mid;
        else high = mid;
    }
    return high;
}
}
}
#endif
