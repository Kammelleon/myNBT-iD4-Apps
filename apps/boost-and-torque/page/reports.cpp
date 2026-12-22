// SPDX-License-Identifier: GPL-3.0-only
// what the page's log tells about its readings and its refreshes
#include "apps/boost-and-torque/page/page.hpp"
#include "apps/boost-and-torque/page/page_runtime.hpp"
#include <string.h>

namespace boost_and_torque {
void Page::Counts::record(const page_values::Changes& changed, const page_values::Changes& delivered) {
    for (unsigned i = 0; i < page_values::Display::count; ++i) {
        if (delivered.models[i]) {
            if (i < page_values::Display::images) ++images;
            else ++texts;
        }
        if (changed.models[i] && !delivered.models[i]) ++failed;
    }
}

void Page::recordDials(const page_values::Display& display, const page_values::Changes& changed,
                       const page_values::Changes& delivered) {
    pthread_mutex_lock(&lock_);
    if (!refresh_ && !closing_) {
        retries_.record(changed, delivered, counts_.unconfirmed);
        shown_.record(display, changed, delivered);
        counts_.record(changed, delivered);
    } else {
        // the page may have been left in between: what was sent is unknown and goes out again
        shown_.record(display, changed, page_values::Changes());
    }
    if (!page_runtime::stopped())
        drawing_.finish(!refresh_ && !closing_, shown_.complete(display), page_runtime::now_ms());
    pthread_mutex_unlock(&lock_);
}

void Page::reportReadings(const page_values::Display& display) {
    unsigned valid = 4;  // set once a first line was written in this visit
    for (unsigned i = 0; i < page_values::dial_count; ++i)
        if (display.dials[i].valid) valid |= 1u << i;
    if (valid == readings_) return;
    if (readings_ & ~valid) watch_.trouble();
    readings_ = valid;
    char text[64];
    snprintf(text, sizeof text, "readings valid:%s%s%s", valid & 1u << page_values::boost ? " boost" : "",
             valid & 1u << page_values::torque ? " torque" : "", valid == 4 ? " none" : "");
    page_runtime::log(text);
}

void Page::summarize() {
    char text[360];
    if (!watch_.summary(text, 230)) return;
    pthread_mutex_lock(&lock_);
    const Counts counts = counts_;
    const unsigned events = torque_events_, period_ms = period_ms_;
    const uint64_t last = torque_sample_.stamp();
    const bool no_boost = !(readings_ & 1u << page_values::boost), no_torque = !(readings_ & 1u << page_values::torque);
    counts_ = Counts();
    torque_events_ = 0;
    pthread_mutex_unlock(&lock_);
    const size_t used = strlen(text);
    snprintf(text + used, sizeof text - used, "; dials %u, texts %u, failed %u, unconfirmed %u, period %u; "
             "torque events/age %u/%u%s%s", counts.images, counts.texts, counts.failed, counts.unconfirmed, period_ms,
             events, page_runtime::since(last, page_runtime::now_ms()),
             no_boost ? " MISSING boost" : "", no_torque ? " MISSING torque" : "");
    page_runtime::log(text);
}
}
