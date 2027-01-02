// SPDX-License-Identifier: GPL-3.0-only
// the gauge and the words in both unit systems
#include "apps/oil-pressure/classic/classic.hpp"
#include <assert.h>

using namespace sport_page;

static oil::Value known(int number) {
    const oil::Value v = {number, true};
    return v;
}

static bool says(const Models& m, unsigned i, const char* text) { return !strcmp(m.texts[i], text); }

int main() {
    Models empty;
    empty.select(oil::View(), units::metric_units());
    assert(empty.start == 31 && empty.count == 21 && empty.text_start == 52 && empty.words == 23);
    assert(empty.ids[0] == 55000 && empty.ids[1] == 55001 && empty.ids[9] == Models::rule);
    assert(says(empty, Models::value, "-") && says(empty, Models::state, "") && says(empty, Models::marks + 4, "8"));
    assert(says(empty, Models::aim_value, "0.0"));

    oil::View v = oil::View();
    v.state = oil::View::running;
    v.now = known(400);
    v.lowest = known(182);
    v.highest = known(444);
    v.celsius = known(93);
    v.rpm = known(2500);
    v.aim = known(600);
    Models m;
    m.select(v, units::metric_units());
    assert(says(m, Models::value, "4.0") && says(m, Models::values, "1.8") && says(m, Models::values + 1, "4.4"));
    assert(says(m, Models::values + 2, "93") && says(m, Models::values + 3, "2500") && says(m, Models::unit, "bar"));
    assert(m.ids[4] == dial::image(55001, 3, 24) && m.ids[5] == dial::image(55001, 4, 24));

    // 6.0 bar: blade 36, the segment that ends there
    assert(says(m, Models::aim_value, "6.0") && m.ids[13 + 5] == Models::aims + 3 * 5 + 2 && m.ids[13] == Models::aims);
    units::Choice imperial = units::metric_units();
    imperial.psi = imperial.fahrenheit = true;
    Models i;
    i.select(v, imperial);
    assert(says(i, Models::value, "58") && says(i, Models::marks + 4, "120") && says(i, Models::unit, "psi"));
    // the pointer stands at the number that is written, 58 of 120
    assert(says(i, Models::values + 2, "199") && i.ids[4] == dial::image(55001, 3, 23));
    v.state = oil::View::off;
    i.select(v, imperial);
    assert(says(i, Models::state, "Engine off"));
    puts("Classic oil pressure verified");
}
