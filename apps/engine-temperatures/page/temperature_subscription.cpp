// SPDX-License-Identifier: GPL-3.0-only
#include "apps/engine-temperatures/page/page.hpp"
#include "apps/engine-temperatures/page/temperature_parser.hpp"
#include <string.h>

namespace temperatures {
namespace {
const char property[] = "engine.temperature";
}

void Page::subscribe() {
    // Registration can call receive synchronously.
    pthread_mutex_lock(&subscription_lock_);
    if (!closing_ && !subscribed_) {
        bmw::BasicString<char> name(property);
        bmw::CdsDelegate handler = {this, receive};
        cdsAddPropertyChangedEventHandler(name, 1000, handler);
        log("CDS engine.temperature subscribed");
        subscribed_ = true;
    }
    pthread_mutex_unlock(&subscription_lock_);
}

// A stable reading may produce no change events.
void Page::requestCurrent() {
    pthread_mutex_lock(&subscription_lock_);
    if (subscribed_) {
        bmw::BasicString<char> name(property);
        bmw::CdsDelegate handler = {this, receive};
        cdsGetPropertyAsync(name, handler);
    }
    pthread_mutex_unlock(&subscription_lock_);
}

void Page::unsubscribe() {
    pthread_mutex_lock(&subscription_lock_);
    pthread_mutex_lock(&lock_);
    closing_ = true;
    sample_ = Sample();
    pthread_mutex_unlock(&lock_);
    if (subscribed_) {
        bmw::BasicString<char> name(property);
        cdsRemovePropertyChangedEventHandler(name);
        subscribed_ = false;
    }
    pthread_mutex_unlock(&subscription_lock_);
}

bool Page::receive(void* object, const bmw::BasicString<unsigned short>& value) {
    Page& page = *static_cast<Page*>(object);
    const unsigned short* text = value.data();
    pthread_mutex_lock(&page.lock_);
    const bool report = !page.closing_ && page.logged_ < 5;
    if (!page.closing_) {
        page.sample_.values = parse(text);
        page.sample_.received = page_runtime::now_ms();
        if (report) ++page.logged_;
    }
    pthread_mutex_unlock(&page.lock_);
    if (report) {
        char line[128] = "CDS engine.temperature ";
        unsigned pos = strlen(line);
        for (; text && *text && pos + 1 < sizeof line; ++text)
            line[pos++] = *text >= 32 && *text < 127 ? char(*text) : '?';
        line[pos] = 0;
        log(line);
        printf("ENGINE_TEMPERATURES %s\n", line);
        fflush(stdout);
    }
    return true;
}
}
