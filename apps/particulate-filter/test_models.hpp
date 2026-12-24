// SPDX-License-Identifier: GPL-3.0-only
// for the tests of the drawn styles: rows of glyphs read back as text, and the readings they show
#ifndef APPS_PARTICULATE_FILTER_TEST_MODELS_HPP
#define APPS_PARTICULATE_FILTER_TEST_MODELS_HPP
#include "apps/particulate-filter/style.hpp"
#include <assert.h>
#include <string.h>
#include <string>

namespace particulate {

inline Value known(int number) {
    const Value v = {number, true};
    return v;
}

// the text of a row of cells whose first model is the rightmost one
inline std::string text(const unsigned* ids, unsigned model, unsigned base, unsigned cells) {
    static const char glyphs[] = "0123456789- . :>";
    std::string shown;
    for (unsigned i = cells; i--;) {
        const unsigned glyph = ids[model - 200 + i] - base;
        assert(glyph < 16);
        if (glyph != 11 && glyph != 13) shown += glyphs[glyph];
    }
    return shown;
}

inline View driving() {
    View v = View();
    v.state = View::idle;
    v.soot_dg = known(184);
    v.exhaust_c = known(312);
    v.drop_mbar = known(24);
    v.since_km = known(286);
    v.average_km = known(416);
    v.count = known(187);
    const int gaps[] = {418, 372, 460, 398};
    for (unsigned i = 0; i < View::gaps; ++i) v.gap_km[i] = known(gaps[i]);
    return v;
}

inline View regenerating() {
    View v = driving();
    v.state = View::running;
    v.soot_dg = known(112);
    v.exhaust_c = known(612);
    v.since_km = known(421);
    v.seconds = 522;
    v.timed = v.whole = true;
    return v;
}

struct Shown {
    sport_page::Models set;
    const unsigned* ids;
    explicit Shown(const View& v, bool imperial = false) : ids(set.ids) {
        units::Choice choice = units::metric_units();
        choice.miles = choice.fahrenheit = imperial;
        set.select(v, choice);
    }
    std::string row(unsigned model, unsigned base, unsigned cells = 4) const { return text(ids, model, base, cells); }
    std::string clock() const { return row(203, 55016, 6); }
    unsigned at(unsigned model) const { return ids[model - 200]; }

    // the sectors of a bar or dial, which count their lit blades together
    unsigned lit(unsigned model, unsigned base, unsigned sectors, unsigned states) const {
        unsigned total = 0;
        for (unsigned i = 0; i < sectors; ++i) {
            const unsigned state = at(model + i) - base - i * states;
            assert(state < states);
            total += state > states - 2 ? states - 2 : state;
        }
        return total;
    }

    void column(unsigned first, const char* since, const char* average, const char* count, unsigned blades) const {
        assert(row(first, 55032, 5) == since && row(first + 12, 55032) == average);
        assert(row(first + 16, 55032, 5) == count);
        assert(lit(first + 5, 55070, 6, 8) == blades);
    }
};

}
#endif
