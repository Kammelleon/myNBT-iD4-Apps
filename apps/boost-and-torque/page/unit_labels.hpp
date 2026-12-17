// SPDX-License-Identifier: GPL-3.0-only
// the dial captions and scale numbers in the shown units; the dials keep their bar and Nm ranges
#ifndef APPS_BOOST_AND_TORQUE_PAGE_UNIT_LABELS_HPP
#define APPS_BOOST_AND_TORQUE_PAGE_UNIT_LABELS_HPP
#include "platform/sport-page/units.hpp"

namespace page_values {
// raDataModels of page_layout.py: two captions, then five scale numbers for each dial
enum { first_label = 40, label_count = 12 };

struct Labels {
    const char* text[label_count];
};

inline Labels unit_labels(const units::Choice& choice) {
    static const char* const bar[] = {"Boost (bar)", "0", "0.5", "1", "1.5", "2"};
    static const char* const psi[] = {"Boost (psi)", "0", "7.3", "14.5", "21.8", "29"};
    static const char* const nm[] = {"Torque (Nm)", "0", "160", "320", "480", "640"};
    static const char* const lbft[] = {"Torque (lb-ft)", "0", "118", "236", "354", "472"};
    Labels labels;
    const char* const* boost = choice.psi ? psi : bar;
    const char* const* torque = choice.pound_feet ? lbft : nm;
    labels.text[0] = boost[0];
    labels.text[1] = torque[0];
    for (unsigned i = 0; i < 5; ++i) {
        labels.text[2+i] = boost[1+i];
        labels.text[7+i] = torque[1+i];
    }
    return labels;
}
}
#endif
