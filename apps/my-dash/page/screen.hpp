// SPDX-License-Identifier: GPL-3.0-only
// My BMW: boost, fuel pressure, mixture, oil pressure, temperatures, fuel and battery, with four buttons
#ifndef APPS_MY_DASH_PAGE_SCREEN_HPP
#define APPS_MY_DASH_PAGE_SCREEN_HPP
#include "apps/my-dash/choices.hpp"
#include "apps/my-dash/page/commands.hpp"
#include "apps/my-dash/page/draw.hpp"
#include "apps/my-dash/page/status.hpp"
#include "platform/sport-page/sport-page.hpp"
#include "platform/sport-page/styled_screen.hpp"

namespace sport_page {
class Dash : public StyledScreen<dash::Models> {
public:
    enum { flap_press, drive_press, map_press, cooling_press, all_presses };

    // the description starts with every symbol, so a blank one has to differ from the first images to be sent
    Dash() : units_() { enter(); choices_ = dash::Choices(true, true, false, false, true); }
    // from OPTION > Settings > Units, or as iDrive has them
    void units(const units::Choice& choice) { units_ = choice; }
    unsigned readings() const { return SPORT_RPM | SPORT_KMH | SPORT_COOLANT | SPORT_OIL; }
    unsigned firstPress() const { return 22; }
    unsigned presses() const { return all_presses; }
    void press(unsigned i, uint64_t now) {
        if (i != drive_press && choices_.diesel) return;
        const bool flashed = i == drive_press ? choices_.drive : i == cooling_press ? choices_.cooling : choices_.mhd;
        if (!flashed || (i == map_press && buttons_.oneMap())) buttons_.refuse(i, now);
        else buttons_.press(i, now, engine_.drive(state_.r[dash::drive]), engine_.running() != 0);
    }
    const char* const* task(uint64_t now) { return buttons_.task(now, choices_.mhd && !choices_.diesel); }
    void taskStarts(uint64_t now) { buttons_.starts(now); }
    void moves(uint64_t now) { buttons_.moves(now); }
    bool cancelTask() const { return buttons_.stop(); }
    void taskEnded(uint64_t now, bool ran) {
        char line[80] = "";
        const unsigned i = buttons_.ended(now, ran, line, sizeof line);
        if (*line) note(line);
        if (i > drive_press) return;
        const unsigned channel = i ? dash::drive : dash::flap;
        dash::Reading& r = state_.r[channel];
        // nbt_switch has read the new drive itself; either is asked again as soon as the reader is back
        r.stamp = i && buttons_.worked(i) ? now : 0;
        r.value = buttons_.value();
        r.asked = now - dash::Diagnostics::every(channel);
    }
    void taskInterrupted() { buttons_.interrupted(); }

    const Feed* feed(unsigned i) const {
        static const Feed feeds[] = {{"engine.consumption", 1000, 1100, true}, {"sensors.fuel", 1000, 2000, true},
                                     {"sensors.battery", 1000, 2000, true},
                                     {"sensors.temperatureInterior", 1000, 2000, true}};
        return i < 4 ? feeds + i : 0;
    }
    void enter() {
        sport::ChannelScale scales[dash::used];
        state_ = dash::State();
        engine_ = dash::Engine();
        since_ = now_ = 0;
        buttons_.enter();
        useChoices(dash::readChoices(DASH_TABLES));
        useChannels(sport::readChannels(DASH_CHANNELS, scales, dash::used) ? scales : 0);
    }
    void useChannels(const sport::ChannelScale* scales) { diagnostics_.use(scales); }
    void useChoices(const dash::Choices& choices) {
        choices_ = choices;
        diagnostics_.useDiesel(choices.diesel);
    }

    void deliver(unsigned i, const char* text, uint64_t ms) {
        if (i == 0) state_.counter.push(text, ms);
        else if (i == 1) {
            state_.range.read(text, ms, "fuel", "range", 0, 3000);
            state_.tank.read(text, ms, "fuel", "tanklevel", 0, 99);
        } else if (i == 2) state_.percent.read(text, ms, "battery", 0, 0, 100);
        else if (i == 3) state_.cabin10.read(text, ms, "temperatureInterior", 0, -600, 900, 100);
    }

    unsigned wantedDids(uint64_t now) const { return diagnostics_.wanted(state_.r, now, since_, engine_.running()); }
    void didRefused(unsigned i) {
        if (i >= dash::used) return;
        diagnostics_.refuse(i);
        state_.r[i] = dash::Reading();
        char line[40];
        snprintf(line, sizeof line, "DID %04X refused", diagnostics_.did(i));
        note(line);
    }
    void didReply(unsigned i, unsigned raw, uint64_t ms) {
        if (i >= dash::used || !ms || diagnostics_.refused(i) || !diagnostics_.answer(state_, i, raw, ms)) return;
        char line[80];
        snprintf(line, sizeof line, "DID %04X raw=%u %s", diagnostics_.did(i), raw,
                 state_.r[i].stamp ? "accepted" : "rejected");
        note(line);
    }

    void expire(uint64_t now) {
        now_ = now;
        if (!since_) since_ = now;
        dash::expire(state_, now);
    }
    void select(const SportData& data, unsigned* ids) {
        engine_.follow(data, now_);
        // whether the engine unit keeps its settings over a long stop is not known
        if (engine_.longOff(now_)) buttons_.lost();
        dash::State s = state_;
        s.runs = engine_.running() != 0;
        s.drive_icon = dash::driveIcon(buttons_, engine_.drive(s.r[dash::drive]), now_);
        s.flap_icon = dash::flapIcon(buttons_, s.r[dash::flap], now_);
        s.map_icon = dash::mapIcon(buttons_, now_);
        s.cooling_icon = dash::coolingIcon(buttons_, now_);
        s.has_water = data.valid & SPORT_COOLANT;
        s.water = data.coolant;
        // the engine's own oil sensor first; iDrive's value once that has not answered for 5 s
        const dash::Reading& sensor = s.r[dash::oil];
        const bool waiting = !diagnostics_.refused(dash::oil) && !sensor.asked && now_ - since_ < 5000;
        s.has_oil = sensor.fresh() || (!waiting && (data.valid & SPORT_OIL));
        s.engine_oil = sensor.fresh() ? dash::whole(sensor.value) : data.oil;
        s.consumption10 = s.counter.tenths(data);
        s.moving = !(data.valid & SPORT_KMH) || data.kmh >= 5;
        render(s, ids);
    }
    void blank(unsigned* ids) {
        dash::State s = dash::State();
        s.consumption10 = -1;
        s.moving = true;
        render(s, ids);
    }

private:
    void render(dash::State& s, unsigned* ids) {
        s.u = units_;
        s.manual = choices_.manual;
        s.diesel = choices_.diesel;
        s.has_mhd = choices_.mhd && !choices_.diesel;
        s.has_drive = choices_.drive;
        s.has_cooling = choices_.cooling && !choices_.diesel;
        s.one_map = buttons_.oneMap();
        dash::Models m;
        dash::draw(s, m);
        show(m, ids);
    }
    units::Choice units_;
    dash::State state_;
    dash::Diagnostics diagnostics_;
    dash::Commands buttons_;
    dash::Choices choices_;
    dash::Engine engine_;
    uint64_t since_, now_;
};
}
#endif
