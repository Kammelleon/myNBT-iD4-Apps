// SPDX-License-Identifier: GPL-3.0-only
// the image models that the drawn styles share: both backdrops, the state, its time and rows of glyphs
#ifndef APPS_PARTICULATE_FILTER_FILTER_FILTER_SET_HPP
#define APPS_PARTICULATE_FILTER_FILTER_FILTER_SET_HPP
#include "apps/particulate-filter/filter/view.hpp"
#include "platform/sport-page/rows.hpp"

namespace particulate {

// panel/numbers_row.py and art/words.py draw the images in these orders
// one model more than the style's own: the picture of the toolbar's button, after the last
template<unsigned last> struct FilterSet : sport_page::RowSet<200, last + 1> {
    enum { left_panels = 55000, right_panels = 55002, words_base = 55004, clock_glyphs = 55016, button = 55400 };
    using sport_page::ImageSet<200, last + 1>::at;
    typedef sport_page::RowSet<200, last + 1> Rows;

    void number(unsigned model, unsigned base, unsigned cells, const Value& v) {
        Rows::number(model, base, cells, v.number, v.valid);
    }
    void tenths(unsigned model, unsigned base, const Value& v) { Rows::tenths(model, base, 3, v.number, v.valid); }

    // models 200 to 208; which unit each side of the panel shows depends on the style
    void frame(const View& v, bool left_imperial, bool right_imperial) {
        at(200) = left_panels + left_imperial;
        at(201) = right_panels + right_imperial;
        at(202) = words_base + v.state;
        this->clock(203, clock_glyphs, v.seconds, v.timed, v.whole);
        at(last + 1) = button + v.burning();
    }
};

}
#endif
