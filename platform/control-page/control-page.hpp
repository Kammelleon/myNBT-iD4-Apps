// SPDX-License-Identifier: GPL-3.0-only
// buttons, each for one request to the engine unit, in tabs behind icons on the left
#ifndef PLATFORM_CONTROL_PAGE_CONTROL_PAGE_HPP
#define PLATFORM_CONTROL_PAGE_CONTROL_PAGE_HPP
#include "platform/control-page/request.hpp"
#include "platform/sport-page/screen.hpp"

namespace control_page {
extern const Look look;
void report(const char* event, const char* detail);

class ControlPage : public sport_page::Screen {
public:
    ControlPage() : now_(0), entered_(0), engine_(0), tab_(0), drawing_(0), refused_(false), chosen_(false),
                    ready_(false), status_("") {}
    unsigned first() const { return 200; }
    unsigned count() const { return 1 + icons(); }
    // a car that starts to roll takes back what is only for standing still
    unsigned readings() const { return SPORT_KMH; }
    unsigned firstText() const { return 220; }
    // the status, the heading and a label for each row
    unsigned texts() const { return 2 + rows(); }
    const char* text(unsigned i) const {
        if (!i || !*status_) return i ? "" : status_;
        return i == 1 ? tab().heading : part(i - 2) ? label(tab().button[i - 2]) : "";
    }
    // a tab with fewer buttons than another hides the rows below them
    unsigned firstPart() const { return 330; }
    unsigned parts() const { return rows(); }
    bool part(unsigned i) const { return i < tab().buttons; }

    void enter() {
        request_ = Request(look);
        entered_ = engine_ = tab_ = 0;
        refused_ = chosen_ = ready_ = false;
    }
    void expire(uint64_t ms) {
        now_ = ms;
        if (!entered_) entered_ = ms;
    }

    // the engine unit's index, once per visit
    unsigned wantedDids(uint64_t) const { return engine_ || refused_ || request_.busy() ? 0 : 1; }
    // some units add a byte behind the index
    void didReply(unsigned, unsigned raw, uint64_t) {
        engine_ = raw > 0xFFFFFF ? raw >> 8 : raw;
        const engine_control::Active* const active = engine_control::app.active;
        if (active && active->engine == engine_) request_.look(now_);
    }
    void didRefused(unsigned) { refused_ = true; }

    unsigned firstPress() const { return 40; }
    // the rows, then the icons
    unsigned presses() const { return rows() + icons(); }
    void press(unsigned i, uint64_t ms) {
        if (i >= rows()) {
            if (i - rows() >= icons()) return;
            tab_ = i - rows();
            chosen_ = true;
            ready_ = false;
        } else if (!ready_) {
            report("press", "the list is still changing");
        } else if (part(i)) {
            const Button& button = tab().button[i];
            const bool wrong = engine_ && !engine_control::supported(engine_);
            report(button.command, wrong ? "wrong engine" : request_.press(button, ms));
        }
    }

    // Rows count only once their own labels are on the screen. An icon takes the knob to the first of its rows.
    unsigned drawn() {
        ready_ = *status_ && drawing_ == tab_;
        const bool first = ready_ && chosen_;
        if (first) chosen_ = false;
        return first ? 60 : 0;
    }

    const char* const* task(uint64_t) { return request_.task(); }
    unsigned taskMs() const { return request_.lasts() ? 0x7FFFFFFF : 20000; }
    void taskStarts(uint64_t ms) { request_.launches(ms); }
    bool cancelTask() const { return request_.cancelled(); }
    void taskTimedOut(uint64_t) { ended(true); }
    void taskEnded(uint64_t, bool ran) { ended(ran); }
    void moves(uint64_t) { request_.moves(); }

    void select(const SportData&, unsigned* ids) {
        if (request_.outcomeCame()) report("outcome", request_.outcome());
        ids[0] = look.first_picture + request_.picture();
        frames(ids);
        drawing_ = tab_;
        status_ = status();
    }
    void blank(unsigned* ids) {
        ids[0] = look.first_picture;
        frames(ids);
        status_ = "";
    }

private:
    enum { patience_ms = 12000 };

    static unsigned icons() { return look.tabs > 1 ? look.tabs : 0; }
    // behind the three pictures: the frame of an icon and that of the chosen one
    void frames(unsigned* ids) const {
        for (unsigned i = 0; i < icons(); ++i) ids[1 + i] = look.first_picture + 3 + (i == drawing_);
    }

    static unsigned rows() {
        unsigned most = 0;
        for (unsigned i = 0; i < look.tabs; ++i) most = look.tab[i].buttons > most ? look.tab[i].buttons : most;
        return most < most_rows ? most : unsigned(most_rows);
    }
    // as it was when the page began to draw, so that the labels of one drawing belong together
    const Tab& tab() const { return look.tab[drawing_]; }

    const char* label(const Button& button) const { return request_.isActive(button) ? button.marked : button.label; }

    // which setting is active, on its own tab
    const char* active() const {
        for (unsigned i = 0; i < tab().buttons; ++i) {
            if (request_.single(tab().button[i])) return look.no_choice;
            if (request_.isActive(tab().button[i])) return tab().button[i].is_active;
        }
        return look.hint;
    }

    // what became of a request stands with its own buttons only
    const char* status() const {
        if (request_.looking()) return look.reading;
        const Button* const last = request_.chosen();
        const bool here = last >= tab().button && last < tab().button + tab().buttons;
        if (request_.busy() && !here) return "Another request is running.";
        if (*request_.message() && here) return request_.message();
        if (engine_) return engine_control::supported(engine_) ? active() : look.wrong_engine;
        return refused_ || now_ - entered_ > patience_ms ? "No answer from the engine." : "Checking the engine...";
    }

    void ended(bool ran) { report("ended", request_.ended(ran)); }

    Request request_;
    uint64_t now_, entered_;
    unsigned engine_, tab_, drawing_;
    bool refused_, chosen_, ready_;
    const char* status_;
};
}
#endif
