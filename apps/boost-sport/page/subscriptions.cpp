// SPDX-License-Identifier: GPL-3.0-only
// subscribe to BMW's vehicle properties while the Sport page owns focus
#include "apps/boost-sport/page/page.hpp"
#include "apps/boost-sport/page/cds.hpp"
#include "apps/boost-sport/page/measurements.hpp"

namespace sport_page {
namespace {
const char* const property[] = {"engine.RPMSpeed", "driving.speedActual", "engine.torque", "engine.temperature"};
const char* const first[] = {"CDS rpm", "CDS speed", "CDS torque", "CDS coolant", "CDS oil"};
}

void Page::subscribe() {
    pthread_mutex_lock(&subscriptions_);
    pthread_mutex_lock(&lock_);
    const bool ready = started_ && shown_ && !closing_ && !failed_ && !subscribed_;
    pthread_mutex_unlock(&lock_);
    if (ready) {
        for (int i = 0; i < 4; ++i) {
            bmw::BasicString<char> name(property[i]);
            bmw::CdsDelegate handler = {&routes_[i], receive};
            cdsAddPropertyChangedEventHandler(name, i == 3 ? 1000 : 150, handler);
        }
        subscribed_ = true;
    }
    pthread_mutex_unlock(&subscriptions_);
}

void Page::requestCurrent() {
    pthread_mutex_lock(&subscriptions_);
    if (subscribed_) {
        for (int i = 0; i < 4; ++i) {
            bmw::BasicString<char> name(property[i]);
            bmw::CdsDelegate handler = {&routes_[i], receive};
            cdsGetPropertyAsync(name, handler);
        }
    }
    pthread_mutex_unlock(&subscriptions_);
}

void Page::unsubscribe() {
    pthread_mutex_lock(&subscriptions_);
    if (subscribed_) {
        for (int i = 0; i < 4; ++i) {
            bmw::BasicString<char> name(property[i]);
            cdsRemovePropertyChangedEventHandler(name);
        }
        subscribed_ = false;
    }
    pthread_mutex_unlock(&subscriptions_);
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
    if (p.shown_ && p.started_ && !p.closing_ && !p.failed_) {
        const uint64_t now = page_runtime::now_ms();
        cds::accept(route.index, complete ? text : 0, p.samples_, now);
        notify = display(p.samples_, now).valid & ~p.seen_;
        if (route.index == rpm && p.samples_[rpm].stamp && p.samples_[rpm].value > 0) notify |= 32 & ~p.seen_;
        p.seen_ |= notify;
        if (p.requested_ & ~missing(p.samples_, now)) {
            p.requested_ = 0;
            unlink(RAM3_SPORT_WANT);
        }
    }
    pthread_mutex_unlock(&p.lock_);
    for (unsigned i = 0; i < 5; ++i) if (notify & (1u << i)) note(first[i]);
    if (notify & 32) note("CDS positive rpm");
    return true;
}
}
