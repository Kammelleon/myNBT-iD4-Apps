// SPDX-License-Identifier: GPL-3.0-only
// refresh the boost and torque page and follow its focus
#include "apps/boost-and-torque/page/page.hpp"
#include "apps/boost-and-torque/page/ram_records.hpp"
#include "apps/boost-and-torque/page/reader_process.hpp"
#include "apps/boost-and-torque/page/page_runtime.hpp"
namespace boost_and_torque {
void Page::setVisible(bool visible) {
    // take the want lock first so a tick cannot republish after blur or close
    pthread_mutex_lock(&want_lock_);
    page_values::Line speed;
    if (page_runtime::stopped()) visible = false;
    if (visible) page_files::read_line(page_runtime::speed_path, speed);
    const uint64_t now_ms = page_runtime::now_ms();
    pthread_mutex_lock(&lock_);
    const bool changed = !closing_ && visible_ != visible;
    const bool start_tick = changed && visible && !pending_;
    if (changed) {
        ++generation_;
        visible_ = visible;
        if (!visible && !page_runtime::stopped()) drawing_.leave();
        if (visible) period_ms_ = page_values::speed_period(speed);
        refresh_ = true;
        if (visible) reader_.focus();
        counts_ = Counts();
        torque_events_ = readings_ = 0;
        pending_ = pending_ || start_tick;
    }
    pthread_mutex_unlock(&lock_);
    if (changed && visible) page_files::publish_want(now_ms, period_ms_);
    if (changed && !visible) page_files::clear_want();
    pthread_mutex_unlock(&want_lock_);
    if (changed) {
        char text[48] = "focus=1";
        if (visible) {
            session_log::keep(page_runtime::log_paths);
            watch_.enter();
            watch_.armed(0);
            shown_at_ms_ = now_ms;
        } else {
            watch_.leave();
            snprintf(text, sizeof text, "focus=0 after %u ms", page_runtime::since(shown_at_ms_, now_ms));
        }
        page_runtime::log(text);
    }
    if (start_tick) postTick(now_ms);
}

template<class Value> bool Page::update(unsigned model, const Value& value) {
    watch_.call("model", model);
    const bool accepted = updateModel(model, value);
    watch_.updated(accepted);
    return accepted;
}
#ifdef DESIGN_BARS
template bool Page::update<bmw::ImageID>(unsigned, const bmw::ImageID&);
#else
namespace {
const unsigned image_models[page_values::dial_count] = {31, 33};
const unsigned split_models[page_values::dial_count] = {35, 36};  // smaller, with their frames from 55100
const unsigned text_models[page_values::dial_count] = {32, 34};
}
// the unit captions in unit_settings.cpp
template bool Page::update<const char*>(unsigned, const char* const&);

page_values::Changes Page::updateDials(const page_values::Display& display, const page_values::Changes& changed) {
    page_values::Changes delivered;
    for (unsigned i = 0; i < page_values::dial_count; ++i) {
        const page_values::Dial& dial = display.dials[i];
        delivered.images[i] = changed.images[i] && update(image_models[i], bmw::ImageID(dial.image)) &&
                              update(split_models[i], bmw::ImageID(dial.image + 100));
        delivered.texts[i] = changed.texts[i] && update(text_models[i], dial.text);
    }
    return delivered;
}
#endif
// false when the page is not shown or may not draw; called under the page's lock
bool Page::begin(uint64_t run) {
    pending_ = false;
    if (!visible_ || closing_ || page_runtime::stopped()) return false;
    watch_.started(run);
    watch_.call("display guard", 0);
    const bool allowed = drawing_.begin();
    watch_.returned();
    if (!allowed) page_runtime::log("display guard refused, the page stands still");
    return allowed;
}

void Page::sample() {
    const uint64_t run = page_runtime::now_ms();
    watch_.waiting(run);
    pthread_mutex_lock(&want_lock_);
    pthread_mutex_lock(&lock_);
    if (!begin(run)) {
        watch_.finished();
        page_files::clear_want();
        pthread_mutex_unlock(&lock_);
        pthread_mutex_unlock(&want_lock_);
        return;
    }
    const unsigned period_ms = period_ms_, token = generation_;
    const units::Choice shown_units = units_;
    const bool relabel = !labeled_ || labels_ != shown_units;
    pthread_mutex_unlock(&lock_);
    page_values::Line boost_line, torque_line;
    page_files::read_line(page_files::boost_path, boost_line);
    torque_sample_.line(torque_line);
    const uint64_t now_ms = page_runtime::now_ms();
    const page_values::Display display = page_values::select(boost_line, torque_line, now_ms, shown_units);
    page_files::publish_want(now_ms, period_ms);
    pthread_mutex_lock(&lock_);
#ifdef DESIGN_BARS
    if (refresh_) painted_[0] = painted_[1] = bars::Row();
    if (labels_ != shown_units) refresh_ = true;
#endif
    if (refresh_) {
        shown_ = page_values::Shown();
        retries_ = page_values::Retries();
    }
    const page_values::Changes changed = retries_.due(display, shown_.compare(display));
    refresh_ = false;
    const bool start_reader = reader_.due(strcmp(display.dials[page_values::boost].text, "--") != 0, now_ms);
    pthread_mutex_unlock(&lock_);
    pthread_mutex_unlock(&want_lock_);
    if (start_reader) {
        watch_.call("reader start", 0);
        page_runtime::log(page_reader::start() ? "reader: started" : "reader: not started");
        watch_.returned();
    }
    reportReadings(display);
    if (relabel) updateLabels(shown_units);
    recordDials(display, changed, updateDials(display, changed));
    // outside want_lock_: close() takes subscription_lock_ before it
    askTorque(page_runtime::now_ms());
    rearm(period_ms, token);
    summarize();
    watch_.finished();
}

void Page::rearm(unsigned period_ms, unsigned token) {
    pthread_mutex_lock(&lock_);
    const bool fallback = !closing_ && visible_ && token == generation_ && !timer_.arm(period_ms, token);
    if (fallback) pending_ = true;
    if (visible_ && token == generation_) watch_.armed(period_ms);
    pthread_mutex_unlock(&lock_);
    if (fallback) post(&tick_, period_ms);
}
}
