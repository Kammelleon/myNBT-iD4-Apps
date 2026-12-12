// SPDX-License-Identifier: GPL-3.0-only
// iDrive page lifecycle, subscriptions and display models
#ifndef ENGINE_TEMPERATURES_PAGE_HPP
#define ENGINE_TEMPERATURES_PAGE_HPP

#include "platform/idrive/idrive_framework.hpp"
#include "platform/idrive/page_runtime.hpp"
#include "apps/engine-temperatures/page/warmup.hpp"
#include "apps/engine-temperatures/ram_files.h"
#include "platform/picture/picture.hpp"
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
    void updateSubscription(unsigned index, bool add);
    static bool receive(void*, const bmw::BasicString<unsigned short>&);
    static bool focus(void*, const bmw::Parcel&);
    void refresh();
    void leave();
    bool clear();
    bool present(const unsigned char* png, unsigned bytes);
    bool writeInput(uint64_t now);
    bool update(uint64_t now);
    bool receiveFrame(uint64_t now);
    bool restart(uint64_t now);

    struct Route { Page* page; unsigned index; };
    enum { temperature, rpm_speed, subscription_count };
    Task tick_, proof_, registration_, poll_;
    const uint64_t started_;
    pthread_mutex_t lock_, subscription_lock_;
    bool visible_, pending_, closing_, subscribed_, entering_, failed_;
    unsigned logged_;
    Route routes_[subscription_count];
    uint64_t last_request_[subscription_count];
    bool waiting_[subscription_count];
    Warmup warmup_;
    unsigned visit_, launches_, sequence_, frame_bytes_, frame_checksum_;
    uint64_t heartbeat_;
    pid_t painter_;
    unsigned char png_[max_bytes];
};
}
#endif
