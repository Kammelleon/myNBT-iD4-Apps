// SPDX-License-Identifier: GPL-3.0-only
// the way since the last regeneration, the steps before it and the readings in both units and without data
#include "apps/particulate-filter/test_models.hpp"
#include <stdio.h>

using namespace particulate;

int main() {
    const Shown empty((View()));
    assert(empty.set.start == 200 && empty.set.count == 57 && empty.at(202) == 55004 && empty.clock().empty());
    assert(empty.row(209, 55032, 5) == "-" && empty.at(214) == 55100 && empty.at(215) == 55190);
    assert(empty.row(221, 55080) == "-" && empty.at(220) == 55240 && empty.at(240) == 55253);
    assert(empty.row(241, 55048, 5) == "-" && empty.at(246) == 55280);
    assert(empty.at(251) == 55280 && empty.at(256) == 55280);

    const Shown idle(driving());
    assert(idle.at(200) == 55000 && idle.at(201) == 55002 && idle.row(209, 55032, 5) == "286");
    assert(idle.at(214) == 55100 + 11 && idle.at(215) == 55191 + 17 && idle.row(216, 55080) == "416");
    const char* const gaps[] = {"418", "372", "460", "398"};
    const unsigned levels[] = {8, 7, 9, 8};
    for (unsigned i = 0; i < 4; ++i)
        assert(idle.row(221 + 5*i, 55080) == gaps[i] && idle.at(220 + 5*i) == 55240 + levels[i]);
    assert(idle.at(240) == 55253 + 6 && idle.row(241, 55048, 5) == "18.4" && idle.at(246) == 55280 + 15);
    assert(idle.row(247, 55048) == "312" && idle.at(251) == 55280 + 12);
    assert(idle.row(252, 55048) == "24" && idle.at(256) == 55280 + 4);

    const Shown hot(regenerating(), true);
    assert(hot.at(200) == 55001 && hot.at(201) == 55003 && hot.clock() == "08:42" && hot.row(209, 55032, 5) == "262");
    assert(hot.at(214) == 55141 + 17 && hot.at(240) == 55266 + 8 && hot.row(221, 55080) == "260");
    assert(hot.row(247, 55064) == "1134" && hot.at(251) == 55313 + 24 && hot.at(246) == 55280 + 9);

    View v = driving();
    v.gap_km[1].valid = false;
    v.gap_km[2] = known(1421);
    const Shown partial(v);
    assert(partial.row(226, 55080) == "-" && partial.at(225) == 55240 && partial.at(230) == 55252);
    assert(partial.row(231, 55080) == "1421");
    puts("Particulate filter history verified");
}
