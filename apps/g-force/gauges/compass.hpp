// SPDX-License-Identifier: GPL-3.0-only
// the arcs' states around the white blade and the tile with the force dot
#ifndef APPS_G_FORCE_GAUGES_COMPASS_HPP
#define APPS_G_FORCE_GAUGES_COMPASS_HPP
#include "apps/g-force/direction.hpp"

namespace sport_page {
namespace compass {
inline unsigned arc(int sector, int blade) {
    const int offset = (blade + 79 - sector*12) % 72;
    return 55002 + sector*27 + (blade < 0 || offset > 25 ? 0 : offset+1);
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
