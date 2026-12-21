// SPDX-License-Identifier: GPL-3.0-only
// OPTION > Settings: the units the dials show, kept in the app's folder, and the units set in iDrive
#include "apps/boost-and-torque/page/page.hpp"
#include "apps/boost-and-torque/page/page_runtime.hpp"
#include "apps/boost-and-torque/page/unit_labels.hpp"
namespace boost_and_torque {
namespace {
const char units_name[] = "vehicle.units";
// how often the car sends its units, and how often a visible page asks while they are not known
const unsigned units_interval_ms = 10000, units_retry_ms = 10000;
}
void Page::configureUnits() {
    for (int mode = 0; mode < units::modes; ++mode) {
        unit_choices_[mode].page = this;
        unit_choices_[mode].mode = units::Mode(mode);
        const bmw::FocusHandler choose = {&unit_choices_[mode], chooseUnits};
        addHandler(units::first_action + mode, choose);
    }
    const bmw::FocusHandler opened = {this, settingsFocus};
    addHandler(units::settings_state, 1, opened);
    unit_mode_ = units::load(page_runtime::units_path);
    showUnits("start");
}

// under the page lock; why names what changed for the log
void Page::showUnits(const char* why) {
    const units::Choice choice = units::resolve(unit_mode_, car_);
    if (choice == units_ && strcmp(why, "start")) return;
    units_ = choice;
    char shown[96], text[159];
    units::describe(choice, shown, sizeof shown);
    snprintf(text, sizeof text, "units %s mode=%s car=%s %s", why, units::name(unit_mode_),
             car_.known ? "known" : "unknown", shown);
    page_runtime::log(text);
}

// under the subscription lock, with the torque subscription
void Page::subscribeUnits() {
    bmw::BasicString<char> name(units_name);
    const bmw::CdsDelegate handler = {this, onUnits};
    cdsAddPropertyChangedEventHandler(name, units_interval_ms, handler);
    cdsGetPropertyAsync(name, handler);
    units_asked_ms_ = page_runtime::now_ms();
}

void Page::unsubscribeUnits() {
    bmw::BasicString<char> name(units_name);
    cdsRemovePropertyChangedEventHandler(name);
}

// a lost or broken first reply would keep Automatic on metric for the whole visit
void Page::askUnits(uint64_t now_ms) {
    pthread_mutex_lock(&subscription_lock_);
    pthread_mutex_lock(&lock_);
    const bool unknown = !closing_ && visible_ && !car_.known;
    pthread_mutex_unlock(&lock_);
    if (unknown && torque_subscribed_ && now_ms >= units_asked_ms_ + units_retry_ms) {
        units_asked_ms_ = now_ms;
        bmw::BasicString<char> name(units_name);
        const bmw::CdsDelegate handler = {this, onUnits};
        cdsGetPropertyAsync(name, handler);
    }
    pthread_mutex_unlock(&subscription_lock_);
}

bool Page::onUnits(void* object, const bmw::BasicString<unsigned short>& value) {
    Page& page = *static_cast<Page*>(object);
    char text[256];
    const unsigned short* wide = value.data();
    unsigned size = 0;
    for (; wide && size < sizeof text - 1 && wide[size]; ++size) {
        text[size] = wide[size] < 0x80 ? char(wide[size]) : '?';
    }
    text[size] = '\0';
    units::Car car = units::Car();
    if (!units::parse(text, car)) return true;
    pthread_mutex_lock(&page.lock_);
    const units::Car& old = page.car_;
    const bool changed = !page.closing_ && (!old.known || car.distance != old.distance ||
        car.consumption != old.consumption || car.temperature != old.temperature || car.torque != old.torque ||
        car.pressure != old.pressure);
    if (changed) {
        char line[159];
        snprintf(line, sizeof line, "units car distance=%d consumption=%d temperature=%d torque=%d pressure=%d",
                 car.distance, car.consumption, car.temperature, car.torque, car.pressure);
        page_runtime::log(line);
        page.car_ = car;
        page.showUnits("car");
    }
    pthread_mutex_unlock(&page.lock_);
    return true;
}

// the radio buttons are checkboxes underneath: a press may untick the ticked one, so all three are sent again
void Page::tickUnits() {
    pthread_mutex_lock(&lock_);
    const units::Mode mode = unit_mode_;
    pthread_mutex_unlock(&lock_);
    for (int i = 0; i < units::modes; ++i) updateModel(units::first_tick + i, i == mode);
}

bool Page::settingsFocus(void* object, const bmw::Parcel& parcel) {
    bool active = false;
    if (!parcel.readBool(active)) return false;
    if (active) static_cast<Page*>(object)->tickUnits();
    return true;
}

bool Page::chooseUnits(void* object, const bmw::Parcel&) {
    const UnitChoice& choice = *static_cast<UnitChoice*>(object);
    Page& p = *choice.page;
    pthread_mutex_lock(&p.lock_);
    const units::Mode before = p.unit_mode_;
    const bool changed = !p.closing_ && before != choice.mode;
    if (changed) {
        p.unit_mode_ = choice.mode;
        p.showUnits("chosen");
    }
    pthread_mutex_unlock(&p.lock_);
    if (changed && !units::save(page_runtime::home_path, page_runtime::units_path, page_runtime::units_tmp,
                                 choice.mode)) {
        // back to the kept choice, so the radio buttons show what the next start will use
        page_runtime::log("units setting not saved");
        pthread_mutex_lock(&p.lock_);
        if (!p.closing_ && p.unit_mode_ == choice.mode) {
            p.unit_mode_ = before;
            p.showUnits("not saved");
        }
        pthread_mutex_unlock(&p.lock_);
    }
    p.tickUnits();
    return true;
}

#ifndef DESIGN_BARS
// the captions and scale numbers; remembered only once every one was taken
void Page::updateLabels(const units::Choice& choice) {
    const page_values::Labels labels = page_values::unit_labels(choice);
    bool all = true;
    for (unsigned i = 0; i < page_values::label_count; ++i) {
        all = update(page_values::first_label + i, labels.text[i]) && all;
    }
    // a refused label is sent again with all the others on the next refresh
    pthread_mutex_lock(&lock_);
    labels_ = choice;
    labeled_ = all;
    pthread_mutex_unlock(&lock_);
}
#endif
}
