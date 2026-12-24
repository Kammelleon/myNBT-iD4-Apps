// SPDX-License-Identifier: GPL-3.0-only
// the dial, the filter's face and the readings in both units and without data
#include "apps/particulate-filter/test_models.hpp"
#include <stdio.h>

using namespace particulate;

int main() {
    const Shown empty((View()));
    assert(empty.set.start == 200 && empty.set.count == 52 && empty.at(202) == 55004 && empty.clock().empty());
    assert(!empty.lit(209, 55170, 8, 8) && empty.at(217) == 55320 && empty.row(218, 55282) == "-");
    assert(empty.row(222, 55250, 5) == "-" && empty.row(227, 55266) == "-" && empty.at(242) == 55120);
    empty.column(231, "-", "-", "-", 0);

    const Shown idle(driving());
    assert(idle.lit(209, 55170, 8, 8) == 19 && idle.at(217) == 55320 + 9 && idle.row(218, 55282) == "312");
    assert(idle.row(222, 55250, 5) == "18.4" && idle.row(227, 55266) == "24");
    idle.column(231, "286", "416", "187", 10);

    const Shown hot(regenerating(), true);
    assert(hot.at(202) == 55009 && hot.clock() == "08:42" && hot.lit(209, 55170, 8, 8) == 37);
    assert(hot.at(217) == 55320 + 20 + 6 && hot.row(218, 55298) == "1134");
    hot.column(231, "262", "258", "187", 15);

    View v = regenerating();
    v.soot_dg = known(0);
    v.exhaust_c = known(900);
    const Shown clean(v);
    assert(clean.at(217) == 55320 && clean.lit(209, 55170, 8, 8) == 48);
    v.soot_dg = known(700);
    assert(Shown(v).at(217) == 55320 + 40);
    puts("Particulate filter gauges verified");
}
