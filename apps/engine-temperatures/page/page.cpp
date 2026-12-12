// SPDX-License-Identifier: GPL-3.0-only
// start, stop and refresh the temperature page
#include "apps/engine-temperatures/page/page.hpp"

namespace temperatures {
namespace {
const unsigned proof_delay = 120000;
const page_guard::Paths paths = {
    TEMPERATURES_HOME, TEMPERATURES_HOME "/armed",
    TEMPERATURES_HOME "/attempt", TEMPERATURES_HOME "/attempt.tmp",
    TEMPERATURES_HOME "/disabled", TEMPERATURES_HOME "/disabled.tmp", RAM3_TEMPERATURES_PAGE_LOADED,
    "/fs/usb0/disable_aacp.txt", "/fs/usb1/disable_aacp.txt"
};
}

Page::Page(bmw::IDispatcher& dispatcher, const char* name, const bmw::Bundle& params, const bmw::Bundle& cfg)
    : PluginApp(dispatcher, bmw::BasicString<char>(name), params, cfg),
      tick_(*this, &Page::refresh), proof_(*this, &Page::prove), registration_(*this, &Page::subscribe),
      poll_(*this, &Page::requestCurrent),
      started_(page_runtime::now_ms()), visible_(false), pending_(false), closing_(false),
      subscribed_(false), entering_(false), failed_(false), logged_(0),
      visit_(0), launches_(0), sequence_(0), frame_bytes_(0), frame_checksum_(0), heartbeat_(0), painter_(0) {
    pthread_mutex_init(&lock_, 0);
    pthread_mutex_init(&subscription_lock_, 0);
    for (unsigned i = 0; i < subscription_count; ++i) {
        routes_[i].page = this;
        routes_[i].index = i;
        last_request_[i] = 0;
        waiting_[i] = false;
    }
    bmw::FocusHandler handler = {this, focus};
    addHandler(10, 1, handler);
}

void Page::schedule() {
    post(&proof_, proof_delay);
    post(&registration_, 3000);
}

void Page::prove() {
    pthread_mutex_lock(&lock_);
    if (!closing_) {
        const uint64_t elapsed = page_runtime::now_ms() - started_;
        if (elapsed < proof_delay) post(&proof_, proof_delay - unsigned(elapsed));
        else log(page_guard::prove(paths) ? "proof: attempt removed" : "proof: unlink failed");
    }
    pthread_mutex_unlock(&lock_);
}

void Page::close() {
    unsubscribe();
    pthread_mutex_lock(&lock_);
    leave();
    pthread_mutex_unlock(&lock_);
    stop();
}

bool Page::focus(void* object, const bmw::Parcel& parcel) {
    bool visible = false;
    if (!parcel.readBool(visible)) return false;
    Page& page = *static_cast<Page*>(object);
    pthread_mutex_lock(&page.lock_);
    if (!visible || page.closing_) {
        page.visible_ = false;
        page.leave();
    } else if (!page.visible_) {
        page.visible_ = page.entering_ = true;
        page.failed_ = false;
        if (!++page.visit_) ++page.visit_;
    }
    const bool start = page.visible_ && !page.pending_;
    if (start) page.pending_ = true;
    pthread_mutex_unlock(&page.lock_);
    printf("ENGINE_TEMPERATURES focus=%u\n", unsigned(visible));
    fflush(stdout);
    if (start) page.post(&page.tick_, 0);
    return true;
}

bmw::PluginApp* create(bmw::IDispatcher& dispatcher, const char* name,
                       const bmw::Bundle& params, const bmw::Bundle& cfg) {
    const char* decision;
    const bool allowed = page_guard::allow(paths, decision);
    log(decision);
    if (!allowed) return 0;
    Page* page = new Page(dispatcher, name, params, cfg);
    if (!page->start()) {
        log("start failed");
        return 0;
    }
    printf("ENGINE_TEMPERATURES ready\n");
    fflush(stdout);
    page->schedule();
    return page;
}

void destroy(bmw::PluginApp* app) {
    // the dispatcher may still reach the page after stop
    static_cast<Page*>(app)->close();
}

struct Descriptor {
    unsigned short major, minor;
    const char* name;
    const char* vendor;
    bmw::PluginApp* (*create)(bmw::IDispatcher&, const char*, const bmw::Bundle&, const bmw::Bundle&);
    void (*destroy)(bmw::PluginApp*);
};
}

extern "C" {
__attribute__((visibility("default"))) temperatures::Descriptor pluginAppInfo =
    {1, 1, "EngineTemperatures", "NBT-Project", temperatures::create, temperatures::destroy};
}
