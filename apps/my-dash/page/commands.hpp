// SPDX-License-Identifier: GPL-3.0-only
// the runs of nbt_switch: the presses first, and the look at the active map when none waits
#ifndef APPS_MY_DASH_PAGE_COMMANDS_HPP
#define APPS_MY_DASH_PAGE_COMMANDS_HPP
#include "apps/my-dash/page/buttons.hpp"
#include "apps/my-dash/page/map_look.hpp"

namespace dash {
class Commands : public Buttons {
public:
    enum { look_again_ms = 3000 };

    Commands() : one_map_(false) {}
    // the page was opened: the map may have been changed elsewhere since
    void enter() {
        forget();
        look_.restart(0);
        one_map_ = false;
    }
    // the engine unit has no MultiMap
    bool oneMap() const { return one_map_; }
    const char* const* task(uint64_t now, bool maps) {
        const char* const* const pressed = Buttons::task(now);
        return pressed || !maps ? pressed : look_.task(now);
    }
    void starts(uint64_t now) {
        if (look_.runs()) look_.starts(now);
        else Buttons::starts(now);
    }
    // the button the run was for, or all after a look; line is for the log
    unsigned ended(uint64_t now, bool ran, char* line, size_t size) {
        static const char* const names[all] = {"flap", "drive", "map", "cooling"};
        char outcome[40];
        if (look_.runs()) {
            const int map = look_.ended(now, ran, outcome, sizeof outcome);
            one_map_ = map == MapLook::no_multimap;
            if (map >= 0) learn(map);
            snprintf(line, size, "active map: %s", outcome);
            return all;
        }
        const unsigned i = Buttons::ended(now, ran, outcome, sizeof outcome);
        if (i < all) snprintf(line, size, "%s %d: %s", names[i], value(), outcome);
        // what became of the map is not clear, so the engine unit is asked
        if (i == map_button && told(i) < 0) look_.restart(now + look_again_ms);
        return i;
    }

private:
    MapLook look_;
    bool one_map_;
};
}
#endif
