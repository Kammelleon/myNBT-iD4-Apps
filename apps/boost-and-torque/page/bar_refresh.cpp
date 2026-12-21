// SPDX-License-Identifier: GPL-3.0-only
// update only the sectors and glyphs that changed since the last accepted drawing
#include "apps/boost-and-torque/page/page.hpp"

namespace boost_and_torque {
void Page::updateLabels(const units::Choice& choice) {
    bool all = true;
    for (unsigned i = 0; i < 2; ++i) {
        const unsigned image = bars::backdrop(i != 0, choice.psi, choice.pound_feet);
        all = update(200+i, bmw::ImageID(image)) && all;
    }
    pthread_mutex_lock(&lock_);
    labels_ = choice;
    labeled_ = all;
    pthread_mutex_unlock(&lock_);
}

bool Page::paint(unsigned row, const bars::Row& wanted, unsigned from, unsigned end) {
    bool all = true;
    for (unsigned i = from; i < end; ++i) {
        unsigned& shown = painted_[row].ids[i];
        if (shown == wanted.ids[i]) continue;
        const bool ok = update(bars::Row::first(row)+i, bmw::ImageID(wanted.ids[i]));
        shown = ok ? wanted.ids[i] : 0;
        all = all && ok;
    }
    return all;
}

page_values::Changes Page::updateDials(const page_values::Display& display, const page_values::Changes& changed) {
    page_values::Changes delivered;
    for (unsigned i = 0; i < page_values::dial_count; ++i) {
        const page_values::Dial& dial = display.dials[i];
        const bool torque = i == page_values::torque;
        bars::Row wanted;
        wanted.track(dial.image - page_values::first_image);
        wanted.value(dial.text, torque, torque ? labels_.pound_feet : labels_.psi);
        delivered.images[i] = changed.images[i] && paint(i, wanted, 0, bars::Row::digits);
        delivered.texts[i] = changed.texts[i] && paint(i, wanted, bars::Row::digits, bars::Row::count);
    }
    return delivered;
}
}
