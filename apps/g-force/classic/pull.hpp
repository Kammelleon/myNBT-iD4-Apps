// SPDX-License-Identifier: GPL-3.0-only
// which arcs of the ring glow and where its point lies; ring.py draws them in this order
#ifndef APPS_G_FORCE_CLASSIC_PULL_HPP
#define APPS_G_FORCE_CLASSIC_PULL_HPP
#include "apps/g-force/direction.hpp"

namespace sport_page {
namespace pull {
enum { arcs = 6, arc_states = 20, tiles = 21, tile = 17, middle = 42, edge = 36 };

// an arc's image: 0 is dark, 10 the pull towards its middle; the pull counts in half segments of 7.5 degrees
inline unsigned arc(unsigned i, int x, int y, bool pulls) {
    if (!pulls) return 0;
    const int towards = (compass::direction(x, y) * 2 + 1) / 3 % 48;
    const int offset = (towards - int(i) * 8 - 4 + 72) % 48 - 24;
    return offset < -9 || offset > 9 ? 0 : offset + 10;
}

inline int place(int mg, int limit) {
    const int offset = (abs(mg) * edge + limit / 2) / limit;
    return middle + (mg < 0 ? -offset : offset);
}

// the point beyond 1.2 g stays at the edge in its direction; no place lies in the four corner tiles
inline void point(unsigned* ids, unsigned blank, int x, int y, bool valid) {
    for (unsigned i = 0; i < tiles; ++i) ids[i] = blank;
    if (!valid) return;
    const int limit = compass::scale(x, y), column = place(x, limit), row = place(-y, limit);
    const int above = row / tile, skipped = above == 0 ? 1 : above == 4 ? 3 : 2;
    ids[above * 5 + column / tile - skipped] = blank + 1 + row % tile * tile + column % tile;
}
}
}
#endif
