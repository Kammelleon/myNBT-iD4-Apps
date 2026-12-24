// SPDX-License-Identifier: GPL-3.0-only
// which image each slice of the filter's glow shows; art/cutaway.py draws them in this order
#ifndef APPS_PARTICULATE_FILTER_FILTER_CUTAWAY_HPP
#define APPS_PARTICULATE_FILTER_FILTER_CUTAWAY_HPP
#include "apps/particulate-filter/filter/view.hpp"

namespace particulate {
namespace cutaway {
enum { slices = 6, steps = 4, count = slices * steps, states = steps + 2 };

// a full picture is soot_full_dg, a scale of the drawing and no limit of the filter
inline unsigned lit(const Value& soot_dg, unsigned out_of = count) {
    if (!soot_dg.valid || soot_dg.number <= 0) return 0;
    if (soot_dg.number >= View::soot_full_dg) return out_of;
    const unsigned level = (soot_dg.number * out_of + View::soot_full_dg / 2) / View::soot_full_dg;
    return level ? level : 1;
}

// slices from the outlet on: dark, the front on each of its steps, or all lit with the front further on
inline unsigned image(unsigned base, unsigned slice, const Value& soot_dg) {
    const unsigned before = slice * steps, level = lit(soot_dg);
    const unsigned own = level <= before ? 0 : level - before;
    return base + slice * states + (own > steps ? steps + 1 : own);
}
}
}
#endif
