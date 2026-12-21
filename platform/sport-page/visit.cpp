// SPDX-License-Identifier: GPL-3.0-only
// keep accepted model selections across focus changes
#include "platform/sport-page/page.hpp"

namespace sport_page {
void Page::fail(const char* reason) {
    reportSilence();
    failed_ = true;
    shown_ = false;
    ++faults_;
    dropTask();
    // the page stands still now, so a focus that comes back starts a new visit
    if (popup_.covered) popup_.covered = focused_ = false;
    watch_.leave();
    char text[96];
    snprintf(text, sizeof text, "page stopped, fault %u: %s", faults_, reason);
    note(text);
    clearRequests();
}

void Page::leave() {
    clearRequests();
    if (!failed_) reportSilence();
    for (unsigned i = 0; i < routeCount_; ++i) routes_[i].poll.blur();
    shown_ = visitPending_ = started_ = popup_.covered = false;
    dropTask();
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
    watch_.call("display guard", 0);
    const Owner who = drawn_ ? ours : owner(install_);
    if (who == unknown || (!drawn_ && who == ours && !beginDrawing())) {
        watch_.returned();
        if (++guardTries_ < 3) {
            visitPending_ = true;
        } else {
            // without the guard no model may change, so the last images stay until the next visit
            fail("display guard unavailable");
        }
        return;
    }
    watch_.returned();
    trial_ = !drawn_ && who == ours;
    started_ = true;
    screen_.enter();
    entered_ = now;
    fallback_ = Fallback();
    if (screen_.dmeFallback()) fallback_.load(files.guard.directory);
    memset(samples_, 0, sizeof samples_);
    for (unsigned i = 0; i < routeCount_; ++i) {
        routes_[i].poll.refresh();
        routes_[i].received_ms = routes_[i].heard_ms = 0;
        routes_[i].heard = 0;
        routes_[i].quiet = false;
    }
    clearRequests();
    valid_ = changes_ = asks_ = timeouts_ = 0;
    firstQuery_ = firstShown_ = readerAsked_ = 0;
    didVisit_ = DidVisit();
    seen_ = permission_.mask = readerStarts_ = 0;
}

// focus can change while the dispatcher waits for a model call to return
bool Page::apply(const unsigned* target, bool clearing) {
    bool accepted = true;
    for (unsigned i = 0; i < screen_.count(); ++i) {
        if (images_[i] == target[i]) continue;
        imagePending_ = true;
        hasImage_ = true;
        pthread_mutex_unlock(&lock_);
        watch_.call("image", screen_.first() + i);
        const bool ok = updateModel(screen_.first() + i, bmw::ImageID(target[i]));
        watch_.updated(ok);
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
    return applyNative(clearing, accepted);
}

// a label or tick that iDrive draws itself; the call lets go of the lock as an image does
template<class Value> bool Page::native(unsigned model, const Value& value, const char* name) {
    imagePending_ = hasImage_ = true;
    pthread_mutex_unlock(&lock_);
    watch_.call(name, model);
    const bool ok = updateModel(model, value);
    watch_.updated(ok);
    pthread_mutex_lock(&lock_);
    imagePending_ = false;
    return ok;
}

// after a model call: false ends apply() with result as its answer
bool Page::next(bool ok, bool clearing, bool& accepted, bool& result) {
    result = !started_ || clearing || ok;
    if (!started_) finishDrawing();
    if (!started_ || (!ok && !clearing)) return false;
    accepted = accepted && ok;
    return true;
}

bool Page::applyNative(bool clearing, bool accepted) {
    bool result = true;
    for (unsigned i = 0; i < screen_.texts() && i < max_texts; ++i) {
        char text[text_size];
        snprintf(text, sizeof text, "%s", screen_.text(i));
        if (sent_[i] && !strcmp(texts_[i], text)) continue;
        const bool ok = native(screen_.firstText() + i, static_cast<const char*>(text), "text");
        sent_[i] = ok;
        if (ok) memcpy(texts_[i], text, sizeof text);
        if (!next(ok, clearing, accepted, result)) return result;
    }
    for (unsigned i = 0; i < screen_.ticks() && i < max_texts; ++i) {
        const bool on = screen_.tick(i);
        if (ticks_[i] == (on ? 2 : 1)) continue;
        const unsigned presses = pressesSeen_;
        const bool ok = native(screen_.firstTick() + i, on, "tick");
        // a press during the call ticked the button again
        ticks_[i] = ok && presses == pressesSeen_ ? (on ? 2 : 1) : 0;
        if (!next(ok, clearing, accepted, result)) return result;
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
