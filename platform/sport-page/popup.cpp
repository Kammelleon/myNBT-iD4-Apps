// SPDX-License-Identifier: GPL-3.0-only
// a screen's own popups, below which the visit goes on without the focus, and the components it hides
#include "platform/sport-page/page.hpp"

namespace sport_page {
namespace {
// the page and its popup hand the focus over in two events; an opening popup takes no other one yet
const unsigned refocus_ms = 700, open_ms = 400;
}

void Page::configurePopups() {
    for (unsigned i = 0; i < screen_.popups() && i < max_popups; ++i) {
        popup_.states[i].page = this;
        popup_.states[i].index = i;
        const bmw::FocusHandler state = {&popup_.states[i], popupFocus};
        addHandler(screen_.firstPopup() + screen_.popups() + i, 1, state);
    }
}

// under the page lock; true when a focus event of the page only tells of its popup
bool Page::covers(bool focused) {
    const uint64_t now = page_runtime::now_ms();
    if (focused == !popup_.covered || (!focused && (!popup_.open || !focused_))) return false;
    // one that iDrive has not shown by now takes no focus, so the page was left
    if (!focused && !popup_.shown && !recent(now, popup_.since, refocus_ms)) return false;
    popup_.covered = !focused;
    popup_.since = now;
    return true;
}

bool Page::popupFocus(void* object, const bmw::Parcel& parcel) {
    const Press& state = *static_cast<Press*>(object);
    Page& p = *state.page;
    bool shown = false;
    if (!parcel.readBool(shown)) return false;
    pthread_mutex_lock(&p.lock_);
    char text[32];
    snprintf(text, sizeof text, "popup %u %s", state.index + 1, shown ? "shown" : "gone");
    note(text);
    // iDrive can restore a covered popup over its replacement or after the page stops ticking
    const bool current = p.popup_.open == state.index + 1;
    const bool restored = shown && !current && !p.closing_;
    if (current && shown != p.popup_.shown) {
        if (!shown) {
            p.popup_.open = 0;
            p.screen_.popupClosed(state.index);
            p.checkTask();
        }
        p.popup_.shown = shown;
        p.popup_.since = page_runtime::now_ms();
    }
    pthread_mutex_unlock(&p.lock_);
    if (restored) p.triggerEvent(p.screen_.firstPopup() + state.index, bmw::Parcel(false));
    return true;
}

// Under the page lock, after the texts were sent. iDrive can answer with a focus event during the call, so the lock is
// let go. A page that does not get the focus back after its popup was left with it.
void Page::syncPopup() {
    if (popup_.covered && !popup_.shown && !recent(page_runtime::now_ms(), popup_.since, refocus_ms)) {
        popup_.covered = focused_ = false;
        leave();
        reportFocus(false, true);
    }
    const unsigned old = popup_.open;
    // after one that was closed from outside, the next waits until the page has the focus again
    const unsigned want = shown_ && started_ && (old || !popup_.covered) ? screen_.popup() : 0;
    if (want == old) return focusPopup();
    popup_.open = want;
    popup_.shown = popup_.focused = false;
    popup_.since = page_runtime::now_ms();
    pthread_mutex_unlock(&lock_);
    if (old) triggerEvent(screen_.firstPopup() + old - 1, bmw::Parcel(false));
    if (want) triggerEvent(screen_.firstPopup() + want - 1);
    pthread_mutex_lock(&lock_);
}

// iDrive remembers where the knob was the last time
void Page::focusPopup() {
    const unsigned open = popup_.open;
    if (!open || popup_.focused || !popup_.shown || recent(page_runtime::now_ms(), popup_.since, open_ms)) return;
    popup_.focused = true;
    const unsigned button = screen_.firstButton(open - 1);
    if (button) {
        pthread_mutex_unlock(&lock_);
        triggerEvent(button);
        pthread_mutex_lock(&lock_);
    }
    if (popup_.open == open) screen_.popupReady(open - 1, page_runtime::now_ms());
}

// Properties 1 and 3: enabled and visible. iDrive gives no answer to one, so it counts as taken.
bool Page::applyParts(bool accepted) {
    static bmw::Parcel yes(true), no(false);
    const unsigned char picture = screen_.picture();
    if (picture != picture_) {
        picture_ = picture;
        imagePending_ = hasImage_ = true;
        pthread_mutex_unlock(&lock_);
        watch_.call("picture", picture);
        screen_.showPicture(*this);
        watch_.returned();
        pthread_mutex_lock(&lock_);
        imagePending_ = false;
        if (!started_) {
            finishDrawing();
            return true;
        }
    }
    for (unsigned i = 0; i < screen_.parts() && i < max_parts; ++i) {
        const bool on = screen_.part(i);
        if (parts_[i] == (on ? 2 : 1)) continue;
        parts_[i] = on ? 2 : 1;
        const unsigned component = screen_.firstPart() + i;
        imagePending_ = hasImage_ = true;
        pthread_mutex_unlock(&lock_);
        watch_.call("part", component);
        setProperty(component, 1, on ? yes : no);
        setProperty(component, 3, on ? yes : no);
        watch_.returned();
        pthread_mutex_lock(&lock_);
        imagePending_ = false;
        if (started_) continue;
        finishDrawing();
        return true;
    }
    if (!accepted) return false;
    if (const unsigned event = screen_.drawn()) {
        pthread_mutex_unlock(&lock_);
        triggerEvent(event);
        pthread_mutex_lock(&lock_);
    }
    return accepted;
}
}
