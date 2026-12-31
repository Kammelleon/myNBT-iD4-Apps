// SPDX-License-Identifier: GPL-3.0-only
// four independent diagnostic channels alongside the shared engine temperature feed
#ifndef APPS_ENGINE_TEMPERATURES_TEMPERATURES_HPP
#define APPS_ENGINE_TEMPERATURES_TEMPERATURES_HPP
#include "platform/sport-page/sport-page.hpp"
#include "platform/sport-page/styled_screen.hpp"
#include "apps/engine-temperatures/style.hpp"
#include "apps/engine-temperatures/page/channels.hpp"
#include "apps/engine-temperatures/home.h"

namespace sport_page {
class Temperatures : public StyledScreen<ThermalPanel> {
    struct Reply {
        uint64_t stamp, logged_ms;
        int logged_c;
        bool rejected, seen_rejection;

        void record(unsigned did, unsigned raw, uint64_t ms, int degrees, bool valid) {
            const bool first = !stamp || (!valid && !seen_rejection);
            stamp = ms;
            rejected = !valid;
            seen_rejection |= rejected;
            const int change = degrees - logged_c;
            if (!first && (recent(ms, logged_ms, 10000) || (change > -5 && change < 5))) return;
            logged_ms = ms;
            logged_c = degrees;
            char message[128];
            snprintf(message, sizeof message, "%04X ms=%llu raw=%u C=%d %s", did,
                     (unsigned long long)stamp, raw, degrees, valid ? "accepted" : "rejected");
            note(message);
        }
    };
    // a rejected channel is asked again before the reader's ten-second idle exit, which would cost a start;
    // the oil sensor has four seconds for its first answer and fifteen after one
    enum { rejectedRetryMs = 8000, firstOilMs = 4000, oilMs = 15000 };
    typedef TempChannels Channels;
    Reply replies[Channels::count];
    Channels channels;
    Sample samples[Channels::count];
    unsigned refused;
    uint64_t now_ms, oil_until_ms;
    ThermalPanel panel;

    void adapt() {
        refused = absent();
        panel.oil_warm = channels.diesel() ? ThermalPanel::diesel_oil_warm : ThermalPanel::warm;
    }

    // never asked: what the car lacks and, in a manual car, the gearbox
    unsigned absent() const { return channels.absent() | (manual_gearbox ? 1u << Channels::gearbox : 0); }

    // The engine's own oil sensor takes the place of iDrive's value, which follows the gauge in the cluster. While its
    // answer is due the oil stays blank; an engine without one keeps iDrive's value.
    SportData measured(SportData data) const {
        if ((refused & (1u << Channels::oil)) || now_ms >= oil_until_ms) return data;
        const Sample& oil = samples[Channels::oil];
        data.valid = oil.stamp ? data.valid | SPORT_OIL : data.valid & ~SPORT_OIL;
        data.oil = oil.value;
        return data;
    }

public:
    Temperatures() : panel(false) { enter(); }
    unsigned readings() const { return SPORT_COOLANT | SPORT_OIL; }

    void enter() {
        channels.load(TEMP_CHANNELS);
        adapt();
        for (unsigned i = 0; i < Channels::count; ++i) {
            replies[i] = Reply();
            samples[i] = Sample();
        }
        panel.revisit();
        now_ms = oil_until_ms = 0;
    }

    void units(const units::Choice& choice) { panel.fahrenheit = choice.fahrenheit; }

    // the install's channels file in place of the built-in table; for tests and enter()
    void useChannels(const TempChannels& table) {
        channels = table;
        adapt();
    }

    unsigned wantedDids(uint64_t now) const {
        unsigned mask = 0;
        for (unsigned i = 0; i < Channels::count; ++i)
            if (!recent(now, replies[i].stamp, replies[i].rejected ? rejectedRetryMs : 2001)) mask |= 1u << i;
        return mask & ~refused;
    }

    void didRefused(unsigned i) {
        if (i >= Channels::count) return;
        refused |= 1u << i;
        samples[i] = Sample();
        if (i == Channels::gearbox) panel.gearboxRate(Sample());
        char message[32];
        snprintf(message, sizeof message, "%04X refused", channels.did(i));
        note(message);
    }

    void didReply(unsigned i, unsigned raw, uint64_t stamp) {
        if (i >= Channels::count || (refused & (1u << i))) return;
        static const int highest[] = {143, 180, 200, 100};
        int degrees = 0;
        const bool fits = channels.degrees(i, raw, degrees) && (i != Channels::oil || !channels.nothing(i, raw));
        const bool valid = stamp && fits && degrees >= (i == Channels::fan ? 0 : -40) &&
                           degrees <= highest[i];
        replies[i].record(channels.did(i), raw, stamp, degrees, valid);
        Sample value = {stamp, degrees};
        const bool gearbox = i == Channels::gearbox;
        if (gearbox && !recent(stamp, samples[i].stamp, 6001)) panel.gearboxRate(Sample());
        samples[i] = valid ? value : Sample();
        if (gearbox) panel.gearboxRate(samples[i]);
        if (valid && i == Channels::oil) oil_until_ms = stamp + oilMs;
    }

    void expire(uint64_t now) {
        now_ms = now;
        if (!oil_until_ms) oil_until_ms = now + firstOilMs;
        for (unsigned i = 0; i < Channels::count; ++i)
            if (!recent(now, samples[i].stamp, 6001)) samples[i] = Sample();
        if (!samples[Channels::gearbox].stamp) panel.gearboxRate(Sample());
    }

    void select(const SportData& data, unsigned* ids) {
        panel.engine(measured(data), now_ms);
        panel.diagnostics(samples[Channels::air], samples[Channels::gearbox]);
        panel.fan(samples[Channels::fan], !(refused & (1u << Channels::fan)));
        show(panel, ids);
    }

    void blank(unsigned* ids) {
        ThermalPanel empty(panel.fahrenheit);
        empty.engine(SportData(), 0);
        empty.diagnostics(Sample(), Sample());
        empty.fan(Sample(), true);
        show(empty, ids);
    }
};
}
#endif
