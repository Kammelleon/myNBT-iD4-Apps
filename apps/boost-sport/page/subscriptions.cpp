// SPDX-License-Identifier: GPL-3.0-only
// query BMW's vehicle properties while the Sport page owns focus
#include "apps/boost-sport/page/page.hpp"
#include "apps/boost-sport/page/cds.hpp"
#include "apps/boost-sport/page/measurements.hpp"

namespace sport_page {
namespace {
const char* const property[] = {"engine.RPMSpeed", "driving.speedActual", "engine.torque", "engine.temperature"};
const char* const first[] = {"CDS rpm", "CDS speed", "CDS torque", "CDS coolant", "CDS oil"};
}

// The Classic GET and change handlers share the same map entry for each name.
// Only the page dispatcher writes the map, with one GET in flight per name.
void Page::requestCurrent() {
    for (int i = 0; i < 4; ++i) {
        pthread_mutex_lock(&lock_);
        const bool ask = shown_ && started_ && !failed_ && !closing_ &&
                         polls_[i].begin(page_runtime::now_ms(), generation_, i == 3 ? 1500 : 300);
        pthread_mutex_unlock(&lock_);
        if (ask) {
            bmw::BasicString<char> name(property[i]);
            bmw::CdsDelegate handler = {&routes_[i], receive};
            cdsGetPropertyAsync(name, handler);
        }
    }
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
    Poll& poll = p.polls_[route.index];
    const uint64_t stamp = poll.finish(now, p.generation_);
    if (stamp && p.shown_ && p.started_ && !p.closing_ && !p.failed_) {
        cds::accept(route.index, complete ? text : 0, p.samples_, stamp);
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
