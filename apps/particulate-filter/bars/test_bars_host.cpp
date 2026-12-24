// SPDX-License-Identifier: GPL-3.0-only
// the filter's slices, readings and column in both units and without data
#include "apps/particulate-filter/test_models.hpp"
#include <stdio.h>

using namespace particulate;

int main() {
    const Shown empty((View()));
    assert(empty.set.start == 200 && empty.set.count == 50 && empty.at(202) == 55004 && empty.clock().empty());
    assert(empty.row(216, 55032) == "-" && empty.row(220, 55032, 5) == "-" && empty.row(225, 55032) == "-");
    assert(!empty.lit(210, 55180, 6, 6) && empty.at(240) == 55120);
    empty.column(229, "-", "-", "-", 0);

    const Shown idle(driving());
    assert(idle.at(200) == 55000 && idle.at(201) == 55002 && idle.at(202) == 55008 && idle.clock().empty());
    assert(idle.row(216, 55032) == "312" && idle.row(220, 55032, 5) == "18.4" && idle.row(225, 55032) == "24");
    assert(idle.lit(210, 55180, 6, 6) == 11 && idle.at(209) == 55170 && idle.at(240) == 55121 + 15);
    idle.column(229, "286", "416", "187", 10);

    const Shown hot(regenerating(), true);
    assert(hot.at(200) == 55001 && hot.at(201) == 55003 && hot.at(202) == 55009 && hot.clock() == "08:42");
    assert(hot.row(216, 55048) == "1134" && hot.row(220, 55032, 5) == "11.2" && hot.lit(210, 55216, 6, 6) == 7);
    hot.column(229, "262", "258", "187", 15);

    View v = regenerating();
    v.whole = false;
    v.soot_dg = known(1183);
    v.drop_mbar = known(-12);
    v.since_km = known(12421);
    const Shown full(v);
    assert(full.clock() == ">08:42" && full.row(220, 55032, 5) == "118.3" && full.row(225, 55032) == "-12");
    assert(full.lit(210, 55216, 6, 6) == 24);
    full.column(229, "12421", "416", "187", 36);
    // a little soot is never drawn as none
    v.soot_dg = known(3);
    assert(Shown(v).lit(210, 55216, 6, 6) == 1);
    puts("Particulate filter bars verified");
}
