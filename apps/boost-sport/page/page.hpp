// SPDX-License-Identifier: GPL-3.0-only
// HMI owns the page and the sidebar throughout the display session
#ifndef APPS_BOOST_SPORT_PAGE_PAGE_HPP
#define APPS_BOOST_SPORT_PAGE_PAGE_HPP
#include "apps/boost-sport/page/samples.hpp"
#include "apps/boost-sport/page/session.hpp"
#include "platform/idrive/idrive_framework.hpp"
#include <pthread.h>

namespace sport_page {
class Page : public bmw::PluginApp {
public:
    Page(bmw::IDispatcher&, const char*, const bmw::Bundle&, const bmw::Bundle&);
    void schedule();
    void close();

private:
    class Task : public bmw::Runnable {
    public:
        typedef void (Page::*Work)();
        Task(Page& page, Work work) : page_(page), work_(work) {}
        void run() { (page_.*work_)(); }
    private:
        Page& page_;
        Work work_;
    };
    struct Subscription {
        Page* page;
        Field index;
    };
    static bool focus(void*, const bmw::Parcel&);
    static bool refresh(void*, const bmw::Parcel&);
    static bool receive(void*, const bmw::BasicString<unsigned short>&);
    void subscribe();
    void requestCurrent();
    void unsubscribe();
    void prove();
    void tick();
    void fail(const char*);
    bool update(uint64_t);
    void requestReader(uint64_t, unsigned);
    Task proof_, tick_;
    pthread_mutex_t lock_, subscriptions_;
    Subscription routes_[4];
    Sample samples_[5];
    bool shown_, pending_, closing_, started_, failed_, subscribed_, readerTried_;
    unsigned generation_, sequence_, seen_, requested_;
    uint64_t created_, entered_, lastFrame_, firstQuery_, lastQuery_;
    pid_t panel_, reader_;
    unsigned char png_[max_bytes];
};
}
#endif
