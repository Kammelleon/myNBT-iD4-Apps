// SPDX-License-Identifier: GPL-3.0-only
// BMW's vehicle properties: change events, and a question for a value that stays quiet
#include "platform/sport-page/page.hpp"
#include "platform/sport-page/cds.hpp"
#include "platform/sport-page/measurements.hpp"

namespace sport_page {
namespace {
const char* const property[] = {"engine.RPMSpeed", "driving.speedActual", "engine.torque", "engine.temperature"};
const unsigned interval_ms[] = {200, 200, 200, 1000};
const char* const first[] = {"CDS rpm", "CDS speed", "CDS torque", "CDS coolant", "CDS oil"};
}

// Subscribing stores the handler before the request leaves, so a later GET finds it in place.
void Page::subscribe() {
    pthread_mutex_lock(&cds_lock_);
    pthread_mutex_lock(&lock_);
    const bool add = !subscribed_ && !closing_;
    pthread_mutex_unlock(&lock_);
    for (int i = 0; add && i < 4; ++i) {
        if (timing_ && i != speed) continue;
        bmw::BasicString<char> name(property[i]);
        bmw::CdsDelegate handler = {&routes_[i], receive};
        cdsAddPropertyChangedEventHandler(name, interval_ms[i], handler);
    }
    if (add) note("CDS subscribed");
    if (add) subscribed_ = true;
    pthread_mutex_unlock(&cds_lock_);
}

void Page::expireGet(unsigned index, uint64_t now) {
    if (!polls_[index].expire(now)) return;
    char message[96];
    snprintf(message, sizeof message, "CDS GET timed out, polling stopped for %s", property[index]);
    note(message);
}

// mark the get under the lock because the handler may run before the request returns
void Page::requestCurrent() {
    pthread_mutex_lock(&cds_lock_);
    for (int i = 0; subscribed_ && i < 4; ++i) {
        if (timing_ && i != speed) continue;
        pthread_mutex_lock(&lock_);
        const uint64_t now = page_runtime::now_ms();
        expireGet(i, now);
        const bool ask = shown_ && started_ && !failed_ && !closing_ &&
                         polls_[i].due(now, samples_[i].stamp, Poll::quiet(i, timing_));
        pthread_mutex_unlock(&lock_);
        if (ask) {
            bmw::BasicString<char> name(property[i]);
            bmw::CdsDelegate handler = {&routes_[i], receive};
            cdsGetPropertyAsync(name, handler);
        }
    }
    pthread_mutex_unlock(&cds_lock_);
}

bool Page::receive(void* object, const bmw::BasicString<unsigned short>& value) {
    Subscription& route = *static_cast<Subscription*>(object);
    Page& p = *route.page;
    const unsigned short* src = value.data();
    char text[160];
    unsigned used = 0;
    while (src && used < sizeof text - 1 && src[used] && src[used] < 128) {
        text[used] = char(src[used]);
        ++used;
    }
    text[used] = 0;
    const bool complete = src && !src[used];
    pthread_mutex_lock(&p.lock_);
    unsigned notify = 0;
    const uint64_t now = page_runtime::now_ms();
    p.expireGet(route.index, now);
    const bool fresh = p.polls_[route.index].answered();
    if (fresh && now && p.shown_ && p.started_ && !p.closing_ && !p.failed_) {
        cds::accept(route.index, complete ? text : 0, p.samples_, now);
        if (route.index == speed)
            p.screen_.speed(now, p.samples_[speed].value, p.samples_[speed].stamp != 0);
        notify = display(p.samples_, now).valid & ~p.seen_;
        if (route.index == rpm && p.samples_[rpm].stamp && p.samples_[rpm].value > 0) notify |= 32 & ~p.seen_;
        p.seen_ |= notify;
        if (p.permission_.narrow(p.samples_, now)) p.writePermission();
    }
    pthread_mutex_unlock(&p.lock_);
    for (unsigned i = 0; i < 5; ++i) if (notify & (1u << i)) note(first[i]);
    if (notify & 32) note("CDS positive rpm");
    return true;
}
}
