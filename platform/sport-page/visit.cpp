// SPDX-License-Identifier: GPL-3.0-only
// keep accepted model selections across focus changes and pass the knob's toolbar buttons to the screen
#include "platform/sport-page/page.hpp"

namespace sport_page {
// a screen with one button has the flag of action 21 alone and follows no cursor
void Page::addButtons() {
    for (unsigned i = 0; screen_.buttons() > 1 && i < screen_.buttons() && i < max_buttons; ++i) {
        buttons_[i].page = this;
        buttons_[i].index = i;
        bmw::FocusHandler pressed = {&buttons_[i], press}, pointed = {&buttons_[i], point};
        if (i) addHandler(21 + i, pressed);
        addHandler(101 + i, 1, pointed);
    }
}

bool Page::press(void* object, const bmw::Parcel&) {
    const Button& b = *static_cast<Button*>(object);
    return b.page->touch(b.index, true);
}

bool Page::point(void* object, const bmw::Parcel& parcel) {
    const Button& b = *static_cast<Button*>(object);
    bool active = false;
    return parcel.readBool(active) && (!active || b.page->touch(b.index, false));
}

bool Page::touch(unsigned button, bool pressed) {
    pthread_mutex_lock(&lock_);
    const bool live = shown_ && !closing_ && !failed_;
    if (live && pressed) screen_.press(button);
    if (live && !pressed) screen_.point(button);
    pthread_mutex_unlock(&lock_);
    return live;
}

void Page::fail(const char* reason) {
    reportSilence();
    failed_ = true;
    shown_ = false;
    ++faults_;
    note(reason);
    clearRequests();
}

void Page::leave() {
    clearRequests();
    if (!failed_) reportSilence();
    for (unsigned i = 0; i < routeCount_; ++i) routes_[i].poll.blur();
    visitPending_ = started_ = false;
    finishDrawing();
}

void Page::finishDrawing() {
    if (!trial_ || imagePending_) return;
    endDrawing(install_, false);
    trial_ = false;
}

void Page::startVisit(uint64_t now) {
    blankTries_ = 0;
    if (!shown_ && !hasImage_) return;
    const Owner who = drawn_ ? ours : owner(install_);
    if (who == unknown || (!drawn_ && who == ours && !beginDrawing())) {
        if (++guardTries_ < 3) {
            visitPending_ = true;
        } else {
            // without the guard no model may change, so the last images stay until the next visit
            fail("display guard unavailable");
        }
        return;
    }
    trial_ = !drawn_ && who == ours;
    started_ = true;
    screen_.enter();
    entered_ = now;
    memset(samples_, 0, sizeof samples_);
    for (unsigned i = 0; i < routeCount_; ++i) {
        routes_[i].poll.refresh();
        routes_[i].received_ms = 0;
    }
    clearRequests();
    firstQuery_ = firstShown_ = readerAsked_ = 0;
    seen_ = permission_.mask = readerStarts_ = refused_ = 0;
}

// focus can change while the dispatcher waits for a model call to return
bool Page::apply(const unsigned* target, bool clearing) {
    bool accepted = true;
    for (unsigned i = 0; i < screen_.count(); ++i) {
        if (images_[i] == target[i]) continue;
        imagePending_ = true;
        hasImage_ = true;
        pthread_mutex_unlock(&lock_);
        const bool ok = updateModel(screen_.first()+i, bmw::ImageID(target[i]));
        pthread_mutex_lock(&lock_);
        imagePending_ = false;
        images_[i] = ok ? target[i] : 0;
        if (!started_) {
            finishDrawing();
            return true;
        }
        if (!ok) {
            if (!clearing) return false;
            accepted = false;
        }
    }
    return accepted;
}

bool Page::blank() {
    if (blankTries_ < 5) ++blankTries_;
    unsigned empty[max_images];
    screen_.blank(empty);
    const bool ok = apply(empty, true);
    if (started_ && ok) hasImage_ = false;
    return ok;
}
}
