// SPDX-License-Identifier: GPL-3.0-only
// focus transitions, confirmation intent and page timers
#include "apps/fault-codes/page/page.hpp"
#include "apps/fault-codes/page/runtime_paths.hpp"
#include <string.h>

namespace faults {

Page::Page(bmw::IDispatcher& dispatcher, const char* name, const bmw::Bundle& params, const bmw::Bundle& config)
    : PluginApp(dispatcher, bmw::BasicString<char>(name), params, config),
      tick_(*this, &Page::tick), rescue_(*this, &Page::rescue), proof_(*this, &Page::prove),
      registration_(*this, &Page::subscribe), wakeup_(wake, this), proof_clock_(startupDue, this),
      registration_clock_(startupDue, this), notice_(*this, log), come_back_(*this, home, log),
      created_(page_runtime::now_ms()), permission_(created_), reader_(created_), asked_(), left_(0), focused_(0),
      last_focused_(0), timer_(0), queued_(0), live_(0), proof_posts_(0), registration_posts_(0), proof_done_(false),
      closing_(false), subscribed_(false), pending_(false), visit_(0), lists_(0), drawing_(false), again_(false),
      shown_(), overview_(), place_(Overview::no_row), fault_(-1), read_line_(), clear_line_(), clear_id_(0),
      listed_(false), drawn_(), texts_(), lit_() {
    pthread_mutex_init(&lock_, 0);
    pthread_mutex_init(&cds_lock_, 0);
    page_runtime::words().load(guard_paths.directory);
    loaded();
    for (unsigned state = home; state <= detail; ++state)
        if (isScreen(state)) registerFocus(state);
    for (unsigned i = 0; i < 2; ++i) {
        const Route read = {this, i ? search_units : read_memory}, cds = {this, i};
        read_routes_[i] = read;
        cds_routes_[i] = cds;
        const bmw::FocusHandler handler = {&read_routes_[i], pressRead};
        addHandler(i ? search_action : read_action, handler);
    }
    const bmw::FocusHandler open = {this, pressUnit}, details = {this, pressDetail}, clear = {this, pressClear};
    addHandler(open_action, open);
    addHandler(detail_action, details);
    addHandler(clear_action, clear);
}

void Page::registerFocus(unsigned state) {
    routes_[state].page = this;
    routes_[state].id = state;
    bmw::FocusHandler handler = {&routes_[state], focus};
    addHandler(state, 1, handler);
}

bool Page::focus(void* object, const bmw::Parcel& parcel) {
    const Route& route = *static_cast<Route*>(object);
    Page& page = *route.page;
    bool focused = false;
    if (!parcel.readBool(focused)) return false;
    pthread_mutex_lock(&page.lock_);
    bool schedule = false;
    if (!page.closing_ && focused) {
        // the first visit is when there is something worth keeping
        session_log::keep(log_paths);
        if (page.focused_ != route.id) page.switchScreen(route.id, page_runtime::now_ms());
        page.draw();
        schedule = !page.pending_;
        page.pending_ = true;
    } else if (page.focused_ == route.id) {
        page.focused_ = 0;
        page.left_ = page_runtime::now_ms();
        ++page.visit_;
    }
    const unsigned ticket = schedule ? ++page.timer_ : 0;
    pthread_mutex_unlock(&page.lock_);
    if (route.id == home) page.come_back_.focus(focused);
    if (schedule) wake(&page, ticket);
    return true;
}

// iDrive passes the row of the list that was pressed
static int pressedRow(const bmw::Parcel& parcel) {
    int row = -1;
    return parcel.readInt32(row) ? row : -1;
}

// the next screen's list is ready when it comes; a draw already running leaves it to that focus
void Page::drawAhead(unsigned state, bool (Page::*screen)(unsigned)) {
    listed_ = false;
    if (!drawing_) {
        drawing_ = true;
        (this->*screen)(state);
        drawing_ = false;
        if (again_) draw();
    }
    listed_ = false;
}

bool Page::pressUnit(void* object, const bmw::Parcel& parcel) {
    Page& page = *static_cast<Page*>(object);
    const int row = pressedRow(parcel);
    pthread_mutex_lock(&page.lock_);
    if (!page.closing_ && page.focused_ == home) {
        page.place_ = page.overview_.unit(row);
        page.fault_ = -1;
        page.drawAhead(unit_screen, &Page::drawUnit);
    }
    pthread_mutex_unlock(&page.lock_);
    return true;
}

bool Page::pressDetail(void* object, const bmw::Parcel& parcel) {
    Page& page = *static_cast<Page*>(object);
    const int row = pressedRow(parcel);
    pthread_mutex_lock(&page.lock_);
    if (!page.closing_ && page.focused_ == unit_screen) {
        page.fault_ = row;
        page.drawAhead(detail, &Page::drawDetail);
    }
    pthread_mutex_unlock(&page.lock_);
    return true;
}

bool Page::pressClear(void* object, const bmw::Parcel&) {
    Page& page = *static_cast<Page*>(object);
    // the press time is taken before the lock, so a wait for it never stretches the two seconds a clear has
    const uint64_t pressed = page_runtime::now_ms();
    pthread_mutex_lock(&page.lock_);
    // only once iDrive has taken the name of the unit this visit is about
    if (!page.closing_ && page.focused_ == confirm_screen && page.drawn_[heading_row]) page.permission_.press(pressed);
    pthread_mutex_unlock(&page.lock_);
    return true;
}

bool Page::pressRead(void* object, const bmw::Parcel&) {
    const Route& route = *static_cast<Route*>(object);
    Page& page = *route.page;
    pthread_mutex_lock(&page.lock_);
    if (!page.closing_ && page.focused_ == home) page.startRead(Kind(route.id), page_runtime::now_ms());
    pthread_mutex_unlock(&page.lock_);
    return true;
}

void Page::switchScreen(unsigned state, uint64_t now) {
    const unsigned previous = last_focused_;
    focused_ = last_focused_ = state;
    ++visit_;
    memset(drawn_, 0, sizeof drawn_);
    for (unsigned i = 0; i < zones; ++i) lit_[i] = -1;
    forgetLists();
    if (state == result_screen) {
        if (previous == confirm_screen) startClear(now);
        else permission_.leave();
        return;
    }
    permission_.leave();
    if (state == confirm_screen && place_ >= 0) permission_.visit(shown_.unit[place_].address, now);
}

}
