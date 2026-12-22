// SPDX-License-Identifier: GPL-3.0-only
// direction of the white blade and position of the force dot
#ifndef APPS_G_FORCE_GAUGES_COMPASS_HPP
#define APPS_G_FORCE_GAUGES_COMPASS_HPP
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

inline unsigned arc(int sector, int blade) {
    const int offset = (blade + 79 - sector*12) % 72;
    return 55002 + sector*27 + (blade < 0 || offset > 25 ? 0 : offset+1);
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

inline int coordinate(int mg, int limit) {
    const int offset = (abs(mg)*44 + limit/2)/limit;
    return 52 + (mg < 0 ? -offset : offset);
}

inline void dot(unsigned* tiles, int x, int y, bool valid) {
    for (int i = 0; i < 21; ++i) tiles[i] = 55164;
    if (!valid) return;
    const int limit = scale(x, y);
    const int column = coordinate(x, limit), row = coordinate(-y, limit);
    // the four corner tiles fall entirely outside the circle
    const int index = row/21*5 + column/21 - (row/21 == 0 ? 1 : row/21 == 4 ? 3 : 2);
    tiles[index] = 55165 + row%21*21 + column%21;
}
}
}
#endif
