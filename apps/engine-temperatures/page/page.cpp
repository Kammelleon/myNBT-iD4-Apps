// SPDX-License-Identifier: GPL-3.0-only
// start, stop and refresh the temperature page
#include "apps/engine-temperatures/page/page.hpp"
#include <string.h>

namespace temperatures {
namespace {
const unsigned proof_delay = 120000;
#define APP_DIR "/var/opt/hmi/data/rw/Plugins/EngineTemperatures"
const page_guard::Paths paths = {
    APP_DIR, APP_DIR "/armed", APP_DIR "/attempt", APP_DIR "/attempt.tmp",
    APP_DIR "/disabled", APP_DIR "/disabled.tmp", RAM3_TEMPERATURES_PAGE_LOADED,
    "/fs/usb0/disable_aacp.txt", "/fs/usb1/disable_aacp.txt"
};
#undef APP_DIR
}

Page::Page(bmw::IDispatcher& dispatcher, const char* name, const bmw::Bundle& params, const bmw::Bundle& cfg)
    : PluginApp(dispatcher, bmw::BasicString<char>(name), params, cfg),
      tick_(*this, &Page::refresh), proof_(*this, &Page::prove), registration_(*this, &Page::subscribe),
      poll_(*this, &Page::requestCurrent),
      started_(page_runtime::now_ms()), visible_(false), pending_(false), closing_(false),
      subscribed_(false), redraw_(true), logged_(0) {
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
    stop();
}

bool Page::focus(void* object, const bmw::Parcel& parcel) {
    bool visible = false;
    if (!parcel.readBool(visible)) return false;
    Page& page = *static_cast<Page*>(object);
    pthread_mutex_lock(&page.lock_);
    page.visible_ = visible && !page.closing_;
    page.redraw_ = true;
    const bool start = page.visible_ && !page.pending_;
    if (start) page.pending_ = true;
    pthread_mutex_unlock(&page.lock_);
    printf("ENGINE_TEMPERATURES focus=%u\n", unsigned(visible));
    fflush(stdout);
    if (start) page.post(&page.tick_, 0);
    return true;
}

void Page::draw(unsigned model, unsigned base, int value, int& previous) {
    if (previous == value) return;
    char digits[12] = "--";
    if (value != missing) snprintf(digits, sizeof digits, "%d", value);
    unsigned short text[16] = {};
    unsigned pos = 0;
    for (; digits[pos]; ++pos) text[pos] = digits[pos];
    if (value != missing) {
        text[pos++] = ' ';
        text[pos++] = 0xb0;
        text[pos] = 'C';
    }
    const bool updated = updateModel(model, bmw::ImageID(image(base, value)));
    if (updateModel(model + 1, bmw::BasicString<unsigned short>(text)) && updated) previous = value;
}

void Page::refresh() {
    pthread_mutex_lock(&lock_);
    pending_ = visible_ && !closing_;
    const bool active = pending_;
    const uint64_t now = page_runtime::now_ms();
    const Readings current = warmup_.sample().at(now);
    const WarmupView view = active ? warmup_.view(now) : WarmupView();
    if (redraw_) {
        shown_.coolant = shown_.oil = missing - 1;
        memset(labels_, 0xff, sizeof labels_);
    }
    redraw_ = false;
    pthread_mutex_unlock(&lock_);
    if (!active) return;
    draw(31, 56000, current.coolant, shown_.coolant);
    draw(33, 56200, current.oil, shown_.oil);
    drawWarmup(view);
    post(&tick_, 500);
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
