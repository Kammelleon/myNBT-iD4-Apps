// SPDX-License-Identifier: GPL-3.0-only
// for the tests of M Gauges and M Bars: the rows of glyphs read back as text, in both unit systems
#ifndef APPS_OIL_PRESSURE_TEST_DRAWN_HPP
#define APPS_OIL_PRESSURE_TEST_DRAWN_HPP
#include <assert.h>
#include <stdio.h>
#include <string>

namespace oil {

inline Value known(int number) {
    const Value v = {number, true};
    return v;
}

inline View running() {
    View v = View();
    v.state = View::running;
    v.now = known(364);
    v.lowest = known(182);
    v.highest = known(1036);
    v.celsius = known(93);
    v.rpm = known(2500);
    v.aim = known(600);
    return v;
}

struct Shown {
    sport_page::Models set;
    explicit Shown(const View& v, bool imperial = false) {
        units::Choice choice = units::metric_units();
        choice.psi = choice.fahrenheit = imperial;
        set.select(v, choice);
    }
    unsigned at(unsigned model) const { return set.ids[model - sport_page::Models::start]; }

    // a row of cells whose first model is the rightmost one
    std::string row(unsigned model, unsigned base, unsigned cells) const {
        std::string shown;
        for (unsigned i = cells; i--;) {
            const unsigned glyph = at(model + i) - base;
            assert(glyph < 14);
            if (glyph != 11 && glyph != 13) shown += "0123456789- ."[glyph];
        }
        return shown;
    }

    // the cells for bar, a stroke and those for psi, of which one side is empty
    std::string pressure(unsigned i) const {
        const unsigned model = 211 + 7 * i, base = i ? 55100 : 55080;
        return row(model, base, 4) + "|" + row(model + 4, base, 3);
    }

    unsigned lit(unsigned model, unsigned base, unsigned sectors) const {
        unsigned total = 0;
        for (unsigned i = 0; i < sectors; ++i) {
            const unsigned state = at(model + i) - base - 8 * i;
            assert(state < 8);
            total += state > 6 ? 6 : state;
        }
        return total;
    }
};

inline void testDrawn(unsigned levels) {
    const Shown empty((View()));
    assert(empty.set.start == 200 && empty.set.count == 60 && !empty.set.words);
    assert(empty.at(200) == 55000 && empty.at(201) == 55002 && empty.at(202) == 55004);
    assert(empty.pressure(0) == "-|" && empty.pressure(1) == "-|" && empty.pressure(2) == "-|");
    assert(!empty.lit(203, levels, 8) && empty.row(232, 55010, 3) == "-" && empty.row(241, 55010, 4) == "-");

    // no target: no words and no red blade
    assert(empty.at(251) == 55400 && empty.at(252) == levels + 64 && empty.at(259) == levels + 64 + 7 * 7);
    const Shown bar(running());
    // 6.0 bar of 8 is blade 36, the last of the sixth sector
    assert(bar.at(251) == 55460 && bar.at(257) == levels + 64 + 7 * 5 + 6 && bar.at(256) == levels + 64 + 7 * 4);
    assert(bar.at(202) == 55004 && bar.pressure(0) == "3.6|");
    assert(bar.pressure(1) == "1.8|" && bar.pressure(2) == "10.4|");
    // 3.64 bar of 8 on 48 blades
    assert(bar.lit(203, levels, 8) == 22);
    assert(bar.row(232, 55010, 3) == "93" && bar.lit(235, 55030, 6) == 17);
    assert(bar.row(241, 55010, 4) == "2500" && bar.lit(245, 55030, 6) == 13);

    const Shown psi(running(), true);
    assert(psi.at(251) == 55400 + 81 + 87);
    assert(psi.at(200) == 55001 && psi.at(201) == 55003);
    assert(psi.pressure(0) == "|53" && psi.pressure(1) == "|26" && psi.pressure(2) == "|150");
    assert(psi.lit(203, levels, 8) == 21 && psi.row(232, 55010, 3) == "199" && psi.lit(235, 55030, 6) == 17);

    View v = running();
    v.state = View::off;
    v.now = known(0);
    v.celsius = known(-12);
    v.rpm = known(9000);
    const Shown off(v);
    assert(off.at(251) == 55400);
    assert(off.at(202) == 55007 && off.pressure(0) == "0.0|" && !off.lit(203, levels, 8));
    assert(off.row(232, 55010, 3) == "-12" && !off.lit(235, 55030, 6) && off.lit(245, 55030, 6) == 36);
}

}
#endif
