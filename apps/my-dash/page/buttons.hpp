// SPDX-License-Identifier: GPL-3.0-only
// the buttons: a press picks the next setting, which one run of nbt_switch sends once the presses rest
#ifndef APPS_MY_DASH_PAGE_BUTTONS_HPP
#define APPS_MY_DASH_PAGE_BUTTONS_HPP
#include "apps/my-dash/home.h"
#include "apps/my-dash/page/outcome.hpp"
#include "apps/my-dash/ram_files.h"
#include <stdint.h>
#include <stdio.h>
#include <string.h>

namespace dash {
// flap: 0 automatic, 1 open, 2 closed; drive: 0 4WD, 1 2WD, 2 Sport; map: 0 to 3; cooling: 0 normal, 1 maximum
class Buttons {
public:
    enum Which { flap_button, drive_button, map_button, cooling_button, all };
    enum Fault { none, failed, engine_off, not_set_up, moving };
    enum { rest_ms = 1500, deadline_ms = 8000, fault_ms = 6000 };

    Buttons() : flight_(all), value_(0), stop_(false), map_read_(false) {
        lost();
        forget();
    }

    // the page was left: nothing that has not been sent goes out later
    void forget() {
        flight_ = all;
        stop_ = false;
        for (unsigned i = 0; i < all; ++i) wanted_[i] = -1, due_[i] = fault_at_[i] = 0, fault_[i] = none;
    }
    // what the engine unit was last told and accepted; -1 when nobody knows
    int told(unsigned i) const { return told_[i]; }
    // a map that was read stays: MHD+ keeps it over a restart of the engine
    void lost() { for (unsigned i = 0; i < all; ++i) if (i != map_button || !map_read_) told_[i] = -1; }
    // the engine unit named its map
    void learn(int map) { told_[map_button] = map, map_read_ = true; }
    // the run was cut short, so its setting may or may not have changed
    void interrupted() { if (flight_ < all) told_[flight_] = -1; }
    // a map is for a standing car: one that rolls takes the change back
    void moves(uint64_t now) {
        if (wanted_[map_button] >= 0) fail(map_button, now, moving);
        if (flight_ == map_button) stop_ = true;
    }
    bool stop() const { return stop_; }
    // the setting on its way, -1 for none
    int coming(unsigned i) const { return wanted_[i] >= 0 ? wanted_[i] : flight_ == i ? value_ : -1; }
    Fault fault(unsigned i, uint64_t now) const { return now - fault_at_[i] < fault_ms ? fault_[i] : none; }

    // the tool behind the button was not chosen at the install: nothing is sent
    void refuse(unsigned i, uint64_t now) { fail(i, now, not_set_up); }

    // mode: what the transfer case reports, -1 unknown
    void press(unsigned i, uint64_t now, int mode, bool runs) {
        fault_[i] = none;
        const int is = flight_ == i ? value_ : i == drive_button ? mode : told_[i];
        const int from = coming(i) >= 0 ? coming(i) : is;
        const int next = after(i, from);
        if (!runs && (i == drive_button || (i == cooling_button && next))) return fail(i, now, engine_off);
        if (i == drive_button && mode < 0) return fail(i, now, failed);
        wanted_[i] = next == is ? -1 : next;
        due_[i] = now + rest_ms;
    }

    const char* const* task(uint64_t now) {
        static const char* const names[all] = {"flap", "drive", "map", "cooling"};
        if (flight_ != all) return 0;
        for (unsigned i = 0; i < all; ++i) {
            if (wanted_[i] < 0 || now < due_[i]) continue;
            flight_ = i;
            value_ = wanted_[i];
            wanted_[i] = -1;
            digit_[0] = '0' + value_;
            digit_[1] = 0;
            starts(now);
            args_[0] = DASH_HOME "/nbt_switch";
            args_[1] = names[i];
            args_[2] = digit_;
            args_[3] = until_;
            args_[4] = id_;
            args_[5] = 0;
            return args_;
        }
        return 0;
    }
    void starts(uint64_t now) {
        snprintf(until_, sizeof until_, "%llu", static_cast<unsigned long long>(now + deadline_ms));
        snprintf(id_, sizeof id_, "%llu", static_cast<unsigned long long>(now));
    }
    // the button the run was for; outcome is for the log
    unsigned ended(uint64_t now, bool ran, char* outcome, size_t size) {
        const unsigned i = flight_;
        const bool cut = stop_;
        flight_ = all;
        stop_ = false;
        if (i == all) return i;
        if (ran) readOutcome(RAM3_DASH_OUTCOME, id_, outcome, size);
        else snprintf(outcome, size, "not-run");
        const bool done = !strcmp(outcome, "done");
        const bool rolls = cut || !strcmp(outcome, "moving"), stands = !strcmp(outcome, "engine-off");
        if (done) told_[i] = value_;
        else if (!unchanged(outcome)) told_[i] = -1;
        if (!done) fail(i, now, stands ? engine_off : rolls ? moving : failed);
        return i;
    }
    int value() const { return value_; }
    bool worked(unsigned i) const { return i < all && fault_[i] == none; }

private:
    // the request never left, or the unit refused it
    static bool unchanged(const char* outcome) {
        static const char* const all_kept[] = {"moving", "engine-off", "cancelled", "late", "no-link"};
        for (unsigned i = 0; i < sizeof all_kept / sizeof *all_kept; ++i)
            if (!strcmp(outcome, all_kept[i])) return true;
        return !strncmp(outcome, "refused-", 8);
    }
    // the flap: open, closed, automatic. The drive: Sport comes before 2WD. Map 1 comes first when none is known
    static int after(unsigned i, int from) {
        if (i == drive_button) return (from + 2) % 3;
        if (i == map_button) return (from + 1) % 4;
        return i == cooling_button ? from != 1 : from < 0 ? 1 : (from + 1) % 3;
    }
    void fail(unsigned i, uint64_t now, Fault why) {
        fault_[i] = why;
        fault_at_[i] = now;
        wanted_[i] = -1;
    }
    unsigned flight_;
    int value_, told_[all], wanted_[all];
    uint64_t due_[all], fault_at_[all];
    Fault fault_[all];
    bool stop_, map_read_;
    char digit_[2], until_[24], id_[24];
    const char* args_[6];
};
}
#endif
