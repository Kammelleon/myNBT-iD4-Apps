// SPDX-License-Identifier: GPL-3.0-only
#ifndef ENGINE_TEMPERATURES_PAGE_HPP
#define ENGINE_TEMPERATURES_PAGE_HPP

#include "platform/idrive/idrive_framework.hpp"
#include "platform/idrive/page_runtime.hpp"
#include "apps/engine-temperatures/page/temperatures.hpp"
#include "apps/engine-temperatures/ram_files.h"
#include <pthread.h>

namespace temperatures {
inline void log(const char* message) {
    page_runtime::log(RAM3_TEMPERATURES_PAGE_LOG, message);
}

class Page : public bmw::PluginApp {
    class Task : public bmw::Runnable {
    public:
        Task(Page& page, void (Page::*action)()) : page_(page), action_(action) {}
        void run() { (page_.*action_)(); }
    private:
        Page& page_;
        void (Page::*action_)();
    };
public:
    Page(bmw::IDispatcher&, const char*, const bmw::Bundle&, const bmw::Bundle&);
    void schedule();
    void close();

private:
    void prove();
    void subscribe();
    void unsubscribe();
    void requestCurrent();
    static bool receive(void*, const bmw::BasicString<unsigned short>&);
    static bool focus(void*, const bmw::Parcel&);
    void refresh();
    void draw(unsigned model, unsigned base, int value, int& previous);

    Task tick_, proof_, registration_;
    const uint64_t started_;
    pthread_mutex_t lock_, subscription_lock_;
    bool visible_, pending_, closing_, subscribed_, redraw_;
    unsigned logged_;
    uint64_t last_request_;
    Sample sample_;
    Readings shown_;
};
}
#endif
