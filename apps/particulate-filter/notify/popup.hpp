// SPDX-License-Identifier: GPL-3.0-only
// the popup itself: its words, its button, and that it goes away by itself
#ifndef APPS_PARTICULATE_FILTER_NOTIFY_POPUP_HPP
#define APPS_PARTICULATE_FILTER_NOTIFY_POPUP_HPP
#include "platform/idrive/idrive_framework.hpp"
#include "platform/idrive/words.hpp"
#include <pthread.h>
#include <stdint.h>

namespace regeneration_notice {

class Popup {
public:
    // ids in art/popup.py
    enum { title_model = 801, first_line = 802, second_line = 803, button_model = 804,
           state = 805, event = 806, dismiss = 807 };
    enum { open_ms = 20000 };

    Popup() : page_(0), shown_(false), closes_(0) { pthread_mutex_init(&lock_, 0); }

    void attach(bmw::PluginApp& page) {
        page_ = &page;
        const bmw::FocusHandler focus = {this, onFocus}, button = {this, onDismiss};
        page.addHandler(state, 1, focus);
        page.addHandler(dismiss, button);
    }

    void open(uint64_t now) {
        page_runtime::show(*page_, title_model, "Filter regeneration");
        page_runtime::show(*page_, first_line, "The particulate filter is cleaning itself.");
        page_runtime::show(*page_, second_line, "If you can, keep driving until it is done.");
        page_runtime::show(*page_, button_model, "OK");
        pthread_mutex_lock(&lock_);
        closes_ = now + open_ms;
        pthread_mutex_unlock(&lock_);
        page_->triggerEvent(event);
    }

    void tick(uint64_t now) {
        pthread_mutex_lock(&lock_);
        const bool due = closes_ && now >= closes_;
        pthread_mutex_unlock(&lock_);
        if (due) hide();
    }

private:
    static bool onFocus(void* context, const bmw::Parcel& parcel) {
        Popup& p = *static_cast<Popup*>(context);
        bool shown = false;
        if (!parcel.readBool(shown)) return false;
        pthread_mutex_lock(&p.lock_);
        p.shown_ = shown;
        pthread_mutex_unlock(&p.lock_);
        return true;
    }

    static bool onDismiss(void* context, const bmw::Parcel&) {
        static_cast<Popup*>(context)->hide();
        return true;
    }

    // iDrive does not check that the popup is still open, and it can show one late
    void hide() {
        pthread_mutex_lock(&lock_);
        const bool shown = shown_;
        shown_ = false;
        if (shown) closes_ = 0;
        pthread_mutex_unlock(&lock_);
        if (shown) page_->triggerEvent(event, bmw::Parcel(false));
    }

    bmw::PluginApp* page_;
    pthread_mutex_t lock_;
    bool shown_;
    uint64_t closes_;
};
}
#endif
