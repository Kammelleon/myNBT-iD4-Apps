// SPDX-License-Identifier: GPL-3.0-only
// brings a page back by itself after the parking picture and after a stop, when the Apps Manager's option is on
#ifndef PLATFORM_COME_BACK_COME_BACK_HPP
#define PLATFORM_COME_BACK_COME_BACK_HPP
#include "platform/come-back/car_signal.hpp"
#include "platform/come-back/open_event.hpp"
#include "platform/come-back/rule.hpp"
#include "platform/idrive/idrive_framework.hpp"
#include "platform/idrive/page_runtime.hpp"
#include "platform/idrive/wakeup.hpp"
#include <pthread.h>

// there when the option is on
#ifndef COME_BACK_OPTION
#define COME_BACK_OPTION "/var/opt/hmi/data/rw/nbt-apps-come-back"
#endif

namespace come_back {
const char option[] = COME_BACK_OPTION;

// iDrive keeps the name of the plugin that was open last over a stop and forgets it when the driver goes elsewhere. The
// next start sends that plugin alone restore_hmi. The answer is an action event, as iDrive often ignores a focusEvent.
class ComeBack {
    enum { restore_hmi = 12, visible_event = 11, look_ms = 200, interval_ms = 200, signals = 2 };

public:
    typedef void (*Log)(const char*);

    // state: the page's first state
    ComeBack(bmw::PluginApp& page, unsigned state, Log log)
        : page_(page), state_(state), log_(log), on_(false), subscribed_(false), closed_(false),
          look_(*this), clock_(wake, this) {
        pthread_mutex_init(&lock_, 0);
    }

    // proven: a page that has not run through a start yet does not open itself at the next one
    void listen(bool proven) {
        on_ = access(option, F_OK) == 0;
        if (!on_) return;
        const bmw::FocusHandler shown = {this, visible}, restored = {this, restore};
        page_.addHandler(state_, visible_event, shown);
        listen_opened(page_, log_);
        if (proven) page_.addHandler(0, restore_hmi, restored);
    }

    void focus(bool on) {
        if (!on_) return;
        pthread_mutex_lock(&lock_);
        rule_.focus(on, page_runtime::now_ms());
        next();
        pthread_mutex_unlock(&lock_);
    }

    // with the page's own car data and under the same lock, so nothing is added while iDrive stops the page
    void subscribe() {
        if (!on_ || subscribed_) return;
        subscribed_ = true;
        static const char* const names[signals] = {"driving.gear", "sensors.PDCStatus"};
        for (unsigned i = 0; i < signals; ++i) {
            const Route route = {this, i};
            routes_[i] = route;
            bmw::BasicString<char> name(names[i]);
            const bmw::CdsDelegate handler = {&routes_[i], receive};
            page_.cdsAddPropertyChangedEventHandler(name, interval_ms, handler);
        }
    }

    void close() {
        pthread_mutex_lock(&lock_);
        closed_ = true;
        pthread_mutex_unlock(&lock_);
        clock_.close();
    }

private:
    struct Route {
        ComeBack* owner;
        unsigned index;
    };
    struct Look : bmw::Runnable {
        explicit Look(ComeBack& owner) : owner_(owner) {}
        void run() { owner_.look(); }
        ComeBack& owner_;
    };

    static bool visible(void* object, const bmw::Parcel& parcel) {
        ComeBack& self = *static_cast<ComeBack*>(object);
        bool on = false;
        if (!parcel.readBool(on)) return false;
        pthread_mutex_lock(&self.lock_);
        self.rule_.visible(on, page_runtime::now_ms());
        self.next();
        pthread_mutex_unlock(&self.lock_);
        return true;
    }

    static bool restore(void* object, const bmw::Parcel&) {
        ComeBack& self = *static_cast<ComeBack*>(object);
        self.log_("open before the stop: back on the screen");
        self.page_.triggerEvent(open_event);
        return true;
    }

    static bool receive(void* object, const bmw::BasicString<unsigned short>& value) {
        const Route& route = *static_cast<Route*>(object);
        ComeBack& self = *route.owner;
        int number = 0;
        if (!read_signal(value.data(), route.index ? "PDCStatus" : "gear", number)) return true;
        pthread_mutex_lock(&self.lock_);
        const uint64_t now = page_runtime::now_ms();
        route.index ? self.rule_.parking(number, now) : self.rule_.gear(number, now);
        self.next();
        pthread_mutex_unlock(&self.lock_);
        return true;
    }

    // under the lock
    void next() {
        if (!closed_ && rule_.pending(page_runtime::now_ms())) clock_.arm(look_ms, 0);
    }

    static void wake(void* object, unsigned) {
        ComeBack& self = *static_cast<ComeBack*>(object);
        self.page_.post(&self.look_, 0);
    }

    void look() {
        pthread_mutex_lock(&lock_);
        const bool due = !closed_ && rule_.due(page_runtime::now_ms());
        next();
        pthread_mutex_unlock(&lock_);
        if (!due) return;
        log_("parking is over: back on the screen");
        page_.triggerEvent(open_event);
    }

    bmw::PluginApp& page_;
    const unsigned state_;
    const Log log_;
    bool on_, subscribed_, closed_;
    Rule rule_;
    Route routes_[signals];
    Look look_;
    pthread_mutex_t lock_;
    page_runtime::Wakeup clock_;
};

}
#endif
