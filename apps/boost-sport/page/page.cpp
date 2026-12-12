// SPDX-License-Identifier: GPL-3.0-only
// one toolbar state with a racing flag and the factory Back behavior
#include "apps/boost-sport/page/page.hpp"
#include "apps/boost-sport/page/image.hpp"

namespace sport_page {
Page::Page(bmw::IDispatcher& d, const char* name, const bmw::Bundle& params, const bmw::Bundle& config)
    : PluginApp(d, bmw::BasicString<char>(name), params, config),
      proof_(*this, &Page::prove), tick_(*this, &Page::tick), rescue_(*this, &Page::rescue), wakeup_(wake, this),
      routes_(), polls_(), permission_(), samples_(),
      shown_(false), pending_(false), closing_(false), started_(false), failed_(false),
      hasImage_(false), readerTried_(false), generation_(0), sequence_(0), seen_(0),
      timer_(0), queued_(0), live_(0), blankTries_(0),
      created_(page_runtime::now_ms()), entered_(0), lastFrame_(0),
      firstQuery_(0), panel_(0), reader_(0) {
    pthread_mutex_init(&lock_, 0);
    for (int i = 0; i < 4; ++i) {
        routes_[i].page = this;
        routes_[i].index = Field(i);
    }
    bmw::FocusHandler state = {this, focus}, flag = {this, refresh};
    addHandler(10, 1, state);
    registerAction(this, 21, flag);
}

// Classic timestamps even post(0) with wall time. One spare slot can pass a
// stranded message after a backward clock step. Late duplicates do no work.
void Page::wake(void* context, unsigned ticket) {
    Page& p = *static_cast<Page*>(context);
    Task* task = 0;
    pthread_mutex_lock(&p.lock_);
    if (!p.closing_ && p.pending_ && ticket == p.timer_ && p.queued_ != 3) {
        const unsigned slot = (p.queued_ & 1) ? 2 : 1;
        task = slot == 1 ? &p.tick_ : &p.rescue_;
        p.queued_ |= slot;
        p.live_ |= slot;
        if (p.queued_ != 3) p.wakeup_.arm(600, ++p.timer_);
    }
    pthread_mutex_unlock(&p.lock_);
    if (task) p.post(task, 0);
}

void Page::schedule() {
    post(&proof_, 120000);
}

void Page::prove() {
    pthread_mutex_lock(&lock_);
    const uint64_t now = page_runtime::now_ms();
    unsigned remaining = 0;
    if (!closing_ && !failed_) {
        if (!created_ || now < created_) fail("clock unavailable");
        else if (now - created_ < 120000) remaining = 120000 - unsigned(now - created_);
        else if (!page_guard::prove(guard)) fail("startup proof failed");
        else note("startup proven");
    }
    pthread_mutex_unlock(&lock_);
    if (remaining) post(&proof_, remaining);
}

void Page::fail(const char* reason) {
    failed_ = true;
    shown_ = false;
    clearRequests();
    disable(reason);
}

bool Page::focus(void* object, const bmw::Parcel& parcel) {
    Page& p = *static_cast<Page*>(object);
    bool active = false;
    const bool ok = parcel.readBool(active);
    pthread_mutex_lock(&p.lock_);
    p.shown_ = ok && active && !p.closing_ && !p.failed_;
    if (!p.shown_) {
        if (p.started_ && !p.failed_) endSession();
        else clearRequests();
        p.started_ = false;
    }
    const bool clear = ok && active && p.failed_ && p.hasImage_ && !p.closing_;
    const bool queue = (p.shown_ || clear) && !p.pending_;
    if (queue && clear) p.blankTries_ = 0;
    if (queue) p.pending_ = true;
    const unsigned ticket = queue ? ++p.timer_ : 0;
    note(p.shown_ ? "focus=1" : "focus=0");
    pthread_mutex_unlock(&p.lock_);
    if (queue) wake(&p, ticket);
    return ok;
}

bool Page::refresh(void* object, const bmw::Parcel&) {
    Page& p = *static_cast<Page*>(object);
    pthread_mutex_lock(&p.lock_);
    const bool live = p.shown_ && !p.closing_ && !p.failed_;
    if (live) for (int i = 0; i < 4; ++i) p.polls_[i].refresh();
    pthread_mutex_unlock(&p.lock_);
    return live;
}

void Page::close() {
    pthread_mutex_lock(&lock_);
    closing_ = true;
    shown_ = false;
    clearRequests();
    if (started_ && !failed_) endSession();
    pthread_mutex_unlock(&lock_);
    wakeup_.close();
    stop();
}

bmw::PluginApp* create(bmw::IDispatcher& dispatcher, const char* name,
                       const bmw::Bundle& params, const bmw::Bundle& cfg) {
    if (!allow()) return 0;
    Page* page = new Page(dispatcher, name, params, cfg);
    if (!page || !page->start()) {
        disable("startup failed");
        return 0;
    }
    page->schedule();
    note("ready");
    return page;
}

void destroy(bmw::PluginApp* app) {
    // the dispatcher may retain posted tasks past stop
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
__attribute__((visibility("default"))) sport_page::Descriptor pluginAppInfo =
    {1, 1, "BoostSport", "NBT-Project", sport_page::create, sport_page::destroy};
}
