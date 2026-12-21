// SPDX-License-Identifier: GPL-3.0-only
// full and split blade states, mixed unit labels and variable length numbers
#include "apps/boost-and-torque/bars/bars.hpp"
#include <assert.h>

static void value(bars::Row& row, unsigned a, unsigned b, unsigned c, unsigned d, unsigned unit) {
    const unsigned i = bars::Row::digits;
    assert(row.ids[i] == a && row.ids[i+1] == b && row.ids[i+2] == c && row.ids[i+3] == d);
    assert(row.ids[i+4] == unit);
}

static void scale(bars::Row& row, unsigned step, unsigned blades) {
    row.track(step);
    for (unsigned i = 0; i < 8; ++i) {
        const unsigned n = blades <= 6*i ? 0 : blades > 6*i+6 ? 7 : blades-6*i;
        assert(row.ids[i] == 55010+8*i+n && row.ids[i+8] == 55074+8*i+n);
    }
}

int main() {
    bars::Row row;
    assert(row.first(0) == 202 && row.first(1) == 223);
    assert(bars::backdrop(false, false, false) == 55000 && bars::backdrop(true, false, false) == 55004);
    assert(bars::backdrop(false, false, true) == 55002 && bars::backdrop(true, true, false) == 55005);
    scale(row, 0, 0);
    row.value("--", false, false);
    value(row, 55150, 55151, 55151, 55151, 55172);
    row.value("--", true, false);
    value(row, 55150, 55151, 55151, 55151, 55180);
    scale(row, 26, 31);
    row.value("1.28", false, false);
    value(row, 55153, 55164, 55170, 55151, 55174);
    row.value("520", true, false);
    value(row, 55145, 55142, 55140, 55151, 55182);
    scale(row, 40, 48);
    row.value("-2.56", false, false);
    value(row, 55150, 55154, 55167, 55168, 55175);
    row.value("-37.1", false, true);
    value(row, 55150, 55143, 55159, 55163, 55179);
    row.value("-999", true, false);
    value(row, 55150, 55149, 55149, 55149, 55183);
    row.value("1475", true, true);
    value(row, 55141, 55144, 55147, 55145, 55187);
}
