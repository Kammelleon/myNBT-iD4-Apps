// SPDX-License-Identifier: GPL-3.0-only
// keep accepted model selections across focus changes
#include "platform/sport-page/page.hpp"

namespace sport_page {
void Page::fail(const char* reason) {
    failed_ = true;
    shown_ = false;
    ++faults_;
    note(reason);
    clearRequests();
}

void Page::leave() {
    clearRequests();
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
    if (who == unknown) {
        fail("display guard unavailable");
        return;
    }
    if (!drawn_ && who == ours) {
        if (!beginDrawing()) {
            fail("display guard write failed");
            return;
        }
        trial_ = true;
    }
    started_ = true;
    screen_.enter();
    entered_ = now;
    memset(samples_, 0, sizeof samples_);
    for (int i = 0; i < 4; ++i) polls_[i].refresh();
    clearRequests();
    firstQuery_ = firstShown_ = readerAsked_ = 0;
    seen_ = permission_.mask = readerStarts_ = refused_ = 0;
}

// focus can change while the dispatcher waits for a model call to return
bool Page::apply(const unsigned* target) {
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
        if (!ok) return false;
    }
    return true;
}

bool Page::blank() {
    ++blankTries_;
    unsigned empty[max_images];
    screen_.blank(empty);
    const bool ok = apply(empty);
    if (started_ && ok) hasImage_ = false;
    return ok;
}
}
