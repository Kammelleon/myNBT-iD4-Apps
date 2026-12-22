// SPDX-License-Identifier: GPL-3.0-only
// the parts of a page that looks built in: factory-style gauges and words that iDrive draws itself
#ifndef PLATFORM_SPORT_PAGE_CLASSIC_HPP
#define PLATFORM_SPORT_PAGE_CLASSIC_HPP
#include "platform/sport-page/dial.hpp"
#include "platform/sport-page/images.hpp"
#include "platform/sport-page/screen.hpp"
#include <stdarg.h>
#include <stdio.h>

namespace sport_page {
// image models from first to last, then as many text models as there are words
template<unsigned first, unsigned last, unsigned word_count> struct ClassicSet : ImageSet<first, last> {
    enum { text_start = last + 1, words = word_count };
    char texts[words][word_size];

    ClassicSet() { memset(texts, 0, sizeof texts); }

    void word(unsigned index, const char* text) { snprintf(texts[index], word_size, "%s", text); }
    void whole(unsigned index, int value, bool valid) {
        valid ? void(snprintf(texts[index], word_size, "%d", value)) : word(index, "-");
    }
    // a value in tenths or hundredths; its sign shows also when the whole part is zero
    void fraction(unsigned index, int value, bool valid, unsigned digits) {
        if (!valid) return word(index, "-");
        const unsigned size = value < 0 ? -value : value, unit = digits == 1 ? 10 : 100;
        snprintf(texts[index], word_size, "%s%u.%0*u", value < 0 ? "-" : "", size / unit, int(digits), size % unit);
    }

    // panel/classic_gauge.py: the sectors from model on; base holds their states and after them the resting pointer
    void gauge(unsigned model, unsigned base, unsigned lit, bool valid) {
        for (unsigned i = 0; i < dial::sectors; ++i) this->at(model + i) = dial::image(base, i, lit);
        if (valid && !lit) this->at(model) = base + dial::sectors * dial::states;
    }
};
}
#endif
