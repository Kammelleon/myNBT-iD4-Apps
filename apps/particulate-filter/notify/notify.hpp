// SPDX-License-Identifier: GPL-3.0-only
// the popup that tells of a regeneration while the page is not shown
#ifndef APPS_PARTICULATE_FILTER_NOTIFY_NOTIFY_HPP
#define APPS_PARTICULATE_FILTER_NOTIFY_NOTIFY_HPP
#include "apps/particulate-filter/filter/filter.hpp"
#include "apps/particulate-filter/home.h"
#include "apps/particulate-filter/notify/popup.hpp"
#include "apps/particulate-filter/notify/reading.hpp"
#include "platform/sport-page/background.hpp"
#include "platform/sport-page/launch.hpp"
#ifndef REGENERATION_START_MS
#define REGENERATION_START_MS 30000
#define REGENERATION_LOOK_TICK_MS 200
#define REGENERATION_REST_TICK_MS 1000
#endif

namespace regeneration_notice {
class Watcher : public sport_page::Background, public bmw::Runnable {
public:
    enum { retry_ms = 6500 };

    Watcher() : page_(0), clock_(wake, this), enabled_(false), shown_(false), closed_(false), subscribed_(false),
                looking_(false), running_(false), started_(0), reader_(0) {
        pthread_mutex_init(&lock_, 0);
    }
    // without a diesel's table nothing is ever asked
    void useChannels(const sport::ChannelScale* scales) {
        source_.use(scales);
        enabled_ = scales[particulate::state_bit].present;
    }

    void start(bmw::PluginApp& page) {
        sport::ChannelScale scales[particulate::file_lines];
        if (!enabled_ && sport::readChannels(FILTER_CHANNELS, scales, particulate::file_lines)) useChannels(scales);
        if (!enabled_) return;
        page_ = &page;
        popup_.attach(page);
        clock_.arm(REGENERATION_START_MS, 0);
    }
    void shown(bool on) {
        pthread_mutex_lock(&lock_);
        shown_ = on;
        if (on) quit();
        pthread_mutex_unlock(&lock_);
    }
    void stop() {
        pthread_mutex_lock(&lock_);
        closed_ = true;
        quit();
        pthread_mutex_unlock(&lock_);
        clock_.close();
    }

    void run() {
        subscribe();
        const uint64_t now = page_runtime::now_ms();
        pthread_mutex_lock(&lock_);
        bool tell = false;
        if (!closed_ && !shown_) tell = look(now);
        const unsigned next = looking_ ? REGENERATION_LOOK_TICK_MS : REGENERATION_REST_TICK_MS;
        const bool again = !closed_;
        pthread_mutex_unlock(&lock_);
        if (tell) popup_.open(now);
        popup_.tick(now);
        if (again) clock_.arm(next, 0);
    }
private:
    static void wake(void* context, unsigned) {
        Watcher& w = *static_cast<Watcher*>(context);
        w.page_->post(&w, 0);
    }
    void subscribe() {
        if (subscribed_) return;
        subscribed_ = true;
        bmw::BasicString<char> name("engine.RPMSpeed");
        const bmw::CdsDelegate handler = {this, engine};
        page_->cdsAddPropertyChangedEventHandler(name, 1000, handler);
        page_->cdsGetPropertyAsync(name, handler);
    }
    static bool engine(void* context, const bmw::BasicString<unsigned short>& value) {
        Watcher& w = *static_cast<Watcher*>(context);
        int rpm = 0;
        if (!engine_speed(value.data(), rpm)) return true;
        pthread_mutex_lock(&w.lock_);
        w.running_ = rpm > 0;
        pthread_mutex_unlock(&w.lock_);
        return true;
    }

    // under the lock; true when the popup is due
    bool look(uint64_t now) {
        detector_.engine(running_, now);
        if (!looks_.on(now, running_)) {
            quit();
            return false;
        }
        if (!looking_) {
            looking_ = true;
            detector_.newLook();
            source_.newLook(now);
            unlink(sport_page::files.did);
        }
        Reading reading;
        uint64_t ms = 0;
        const bool fresh = source_.take(now, reading, ms);
        const bool tell = fresh && detector_.read(reading, ms);
        // an answer that settles it ends the look early, so another app's reader gets the tunnel
        if (fresh && (detector_.told() || reading.running == no || reading.requested == no)) {
            looks_.done(now);
            quit();
        } else {
            ask(now);
        }
        return tell;
    }

    void ask(uint64_t now) {
        sport_page::Permission permission = {now, source_.mask()};
        char line[40];
        const int size = permission.format(line, sizeof line);
        const sport_page::Files& files = sport_page::files;
        if (size <= 0 || !publish(files.want, files.want_tmp, line, size)) return;
        if (sport_page::alive(reader_) || (started_ && now - started_ < retry_ms)) return;
        started_ = now;
        reader_ = sport_page::launch(files.reader);
    }

    // under the lock; only what this watcher started is ended
    void quit() {
        if (!looking_) return;
        looking_ = false;
        started_ = 0;
        unlink(sport_page::files.want);
        if (sport_page::alive(reader_)) sport_page::end(reader_);
        reader_ = 0;
    }

    bmw::PluginApp* page_;
    page_runtime::Wakeup clock_;
    pthread_mutex_t lock_;
    bool enabled_, shown_, closed_, subscribed_, looking_, running_;
    uint64_t started_;
    pid_t reader_;
    Detector detector_;
    Looks looks_;
    Source source_;
    Popup popup_;
};
}
#endif
