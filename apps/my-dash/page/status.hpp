// SPDX-License-Identifier: GPL-3.0-only
// what the engine does and what the icons say about the drive, the flap, the map and the cooling
#ifndef APPS_MY_DASH_PAGE_STATUS_HPP
#define APPS_MY_DASH_PAGE_STATUS_HPP
#include "apps/my-dash/page/buttons.hpp"
#include "apps/my-dash/page/diagnostics.hpp"

namespace dash {
class Engine {
public:
    enum { idle_from_rpm = 400, long_ms = 180000 };

    Engine() : running_(0), still_(0) {}
    // since when it runs, zero when it does not. A missing speed changes nothing
    uint64_t running() const { return running_; }
    void follow(const SportData& data, uint64_t now) {
        const bool known = data.valid & SPORT_RPM, turns = data.rpm >= idle_from_rpm;
        if (known) running_ = !turns ? 0 : running_ ? running_ : now;
        if (!known || turns) still_ = 0;
        else if (!still_) still_ = now;
    }
    bool longOff(uint64_t now) const { return still_ && now - still_ > long_ms; }

    // xDelete's mode: 0 4WD, 1 2WD, 2 Sport, -1 unknown. With the engine off the transfer case does not say 4WD either,
    // so anything else counts only once the engine has run for a moment
    int drive(const Reading& r) const {
        const int is = r.fresh() ? whole(r.value) : -1;
        return is < 0 || is > 2 || (is && (!running_ || r.stamp < running_ + settle_ms)) ? -1 : is;
    }

private:
    uint64_t running_, still_;
};

// unknown, 4WD, 2WD, Sport, the three on their way, failed, engine off, not set up
inline unsigned driveIcon(const Buttons& buttons, int drive, uint64_t now) {
    const int next = buttons.coming(Buttons::drive_button);
    const Buttons::Fault fault = buttons.fault(Buttons::drive_button, now);
    return next >= 0 ? 4 + next : fault ? 6 + fault : drive + 1;
}

// unknown, open, closed, forced open, forced shut, the three on their way, failed, not set up; 4A65 is 1 when closed
inline unsigned flapIcon(const Buttons& buttons, const Reading& r, uint64_t now) {
    const int next = buttons.coming(Buttons::flap_button), shut = r.fresh() ? whole(r.value) : -1;
    const Buttons::Fault fault = buttons.fault(Buttons::flap_button, now);
    if (next >= 0) return 5 + next;
    if (fault) return fault == Buttons::not_set_up ? 9 : 8;
    const int told = buttons.told(Buttons::flap_button);
    if (told > 0) return 2 + told;
    return shut == 0 ? 1 : shut == 1 ? 2 : 0;
}

// none known, map 1 to 4 lit, the four on their way, failed, the car rolls
inline unsigned mapIcon(const Buttons& buttons, uint64_t now) {
    const int next = buttons.coming(Buttons::map_button);
    const Buttons::Fault fault = buttons.fault(Buttons::map_button, now);
    return next >= 0 ? 5 + next : fault ? (fault == Buttons::moving ? 10 : 9) : 1 + buttons.told(Buttons::map_button);
}

// normal or unknown, maximum, the two on their way, failed, engine off
inline unsigned coolingIcon(const Buttons& buttons, uint64_t now) {
    const int next = buttons.coming(Buttons::cooling_button);
    const Buttons::Fault fault = buttons.fault(Buttons::cooling_button, now);
    if (next >= 0) return 2 + next;
    return fault ? (fault == Buttons::engine_off ? 5 : 4) : buttons.told(Buttons::cooling_button) == 1;
}
}
#endif
