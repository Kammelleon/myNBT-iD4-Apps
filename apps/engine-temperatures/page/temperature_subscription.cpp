// SPDX-License-Identifier: GPL-3.0-only
// receive temperature and RPM changes even when the page is hidden
#include "apps/engine-temperatures/page/page.hpp"
#include "apps/engine-temperatures/page/temperature_parser.hpp"
#include <string.h>

namespace temperatures {
namespace {
const char* const properties[] = {"engine.temperature", "engine.RPMSpeed"};
const unsigned intervals_ms[] = {1000, 200};
const unsigned poll_interval_ms = 2500;

void logTemperature(const unsigned short* text) {
    char line[128] = "CDS engine.temperature ";
    unsigned pos = strlen(line);
    for (; text && *text && pos + 1 < sizeof line; ++text)
        line[pos++] = *text >= 32 && *text < 127 ? char(*text) : '?';
    line[pos] = 0;
    log(line);
    printf("ENGINE_TEMPERATURES %s\n", line);
    fflush(stdout);
}
}

void Page::updateSubscription(unsigned index, bool add) {
    bmw::BasicString<char> name(properties[index]);
    bmw::CdsDelegate handler = {&routes_[index], receive};
    if (add) cdsAddPropertyChangedEventHandler(name, intervals_ms[index], handler);
    else cdsRemovePropertyChangedEventHandler(name);
}

void Page::subscribe() {
    pthread_mutex_lock(&subscription_lock_);
    const bool add = !closing_ && !subscribed_;
    if (add) {
        for (unsigned i = 0; i < subscription_count; ++i) updateSubscription(i, true);
        subscribed_ = true;
        log("CDS engine.temperature and engine.RPMSpeed subscribed");
    }
    pthread_mutex_unlock(&subscription_lock_);
    if (add) post(&poll_, poll_interval_ms);
}

void Page::requestCurrent() {
    pthread_mutex_lock(&subscription_lock_);
    const bool active = subscribed_;
    for (unsigned i = 0; active && i < subscription_count; ++i) {
        pthread_mutex_lock(&lock_);
        const uint64_t now = page_runtime::now_ms();
        const uint64_t received = i == temperature ? warmup_.sample().received : warmup_.rpmReceived();
        const bool ask = now && askDue(now, received, last_request_[i], waiting_[i]);
        if (ask) {
            last_request_[i] = now;
            waiting_[i] = true;
        }
        pthread_mutex_unlock(&lock_);
        if (ask) {
            bmw::BasicString<char> name(properties[i]);
            bmw::CdsDelegate handler = {&routes_[i], receive};
            cdsGetPropertyAsync(name, handler);
        }
    }
    pthread_mutex_unlock(&subscription_lock_);
    if (active) post(&poll_, poll_interval_ms);
}

void Page::unsubscribe() {
    pthread_mutex_lock(&subscription_lock_);
    pthread_mutex_lock(&lock_);
    closing_ = true;
    pthread_mutex_unlock(&lock_);
    if (subscribed_) {
        for (unsigned i = 0; i < subscription_count; ++i) updateSubscription(i, false);
        subscribed_ = false;
    }
    pthread_mutex_unlock(&subscription_lock_);
}

bool Page::receive(void* object, const bmw::BasicString<unsigned short>& value) {
    Route& route = *static_cast<Route*>(object);
    Page& page = *route.page;
    const unsigned short* text = value.data();
    pthread_mutex_lock(&page.lock_);
    const uint64_t now = page_runtime::now_ms();
    bool report = false;
    page.waiting_[route.index] = false;
    if (!page.closing_ && now) {
        if (route.index == temperature) {
            page.warmup_.record(parse(text), now);
            report = page.logged_ < 5;
            if (report) ++page.logged_;
        } else {
            page.warmup_.engine(parseRpm(text), now);
        }
    }
    pthread_mutex_unlock(&page.lock_);
    if (report) logTemperature(text);
    return true;
}
}
