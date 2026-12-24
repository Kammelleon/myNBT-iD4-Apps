// SPDX-License-Identifier: GPL-3.0-only
// the image models that the drawn styles share: both backdrops, the state, its time and rows of glyphs
#ifndef APPS_PARTICULATE_FILTER_FILTER_FILTER_SET_HPP
#define APPS_PARTICULATE_FILTER_FILTER_FILTER_SET_HPP
#include "apps/particulate-filter/filter/view.hpp"
#include "platform/sport-page/images.hpp"

namespace particulate {

// art/numbers_row.py and art/words.py draw the images in these orders
template<unsigned last> struct FilterSet : sport_page::ImageSet<200, last> {
    enum { blank = 11, point, narrow, colon, more, glyphs };
    enum { left_panels = 55000, right_panels = 55002, words_base = 55004, clock_glyphs = 55016 };
    using sport_page::ImageSet<200, last>::at;

    void number(unsigned model, unsigned base, unsigned cells, const Value& v) {
        sport_page::ImageSet<200, last>::number(model, base, cells, v.number, v.valid);
    }

    // from the right: the tenth, the point and three digits
    void tenths(unsigned model, unsigned base, const Value& v) {
        const Value whole = {v.number / 10, v.valid};
        at(model) = base + (v.valid ? v.number % 10 : blank - 1);
        at(model + 1) = base + (v.valid ? point : narrow);
        if (v.valid) return number(model + 2, base, 3, whole);
        for (unsigned i = 2; i < 5; ++i) at(model + i) = base + blank;
    }

    // from the right: seconds, a colon, minutes and a sign when it began before anyone looked
    void clock(unsigned model, const View& v) {
        const unsigned minutes = v.seconds / 60 > 99 ? 99 : v.seconds / 60, seconds = v.seconds % 60;
        const unsigned cells[] = {seconds % 10, seconds / 10, colon, minutes % 10, minutes / 10,
                                  unsigned(v.whole ? blank : more)};
        for (unsigned i = 0; i < 6; ++i)
            at(model + i) = clock_glyphs + (v.timed ? cells[i] : unsigned(i == 2 ? narrow : blank));
    }

    // models 200 to 208; which unit each side of the panel shows depends on the style
    void frame(const View& v, bool left_imperial, bool right_imperial) {
        at(200) = left_panels + left_imperial;
        at(201) = right_panels + right_imperial;
        at(202) = words_base + v.state;
        clock(203, v);
    }
};

}
#endif
