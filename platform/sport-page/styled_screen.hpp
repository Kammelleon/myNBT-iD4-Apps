// SPDX-License-Identifier: GPL-3.0-only
// a screen over the models of the style it was built with; Classic also has words, the other styles draw theirs
#ifndef PLATFORM_SPORT_PAGE_STYLED_SCREEN_HPP
#define PLATFORM_SPORT_PAGE_STYLED_SCREEN_HPP
#include "platform/sport-page/images.hpp"
#include "platform/sport-page/screen.hpp"

namespace sport_page {
template<class Set, unsigned count = Set::words> struct Words {
    char texts[count][word_size];
    Words() { memset(texts, 0, sizeof texts); }
    void keep(const Set& set) { memcpy(texts, set.texts, sizeof texts); }
    const char* at(unsigned i) const { return texts[i]; }
};
template<class Set> struct Words<Set, 0> {
    void keep(const Set&) {}
    const char* at(unsigned) const { return ""; }
};

template<class Set> class StyledScreen : public Screen {
public:
    unsigned first() const { return Set::start; }
    unsigned count() const { return Set::count; }
    unsigned firstText() const { return Set::text_start; }
    unsigned texts() const { return Set::words; }
    const char* text(unsigned i) const { return words_.at(i); }

protected:
    ~StyledScreen() {}
    void show(const Set& set, unsigned* ids) {
        copy(set, ids);
        words_.keep(set);
    }

private:
    Words<Set> words_;
};
}
#endif
