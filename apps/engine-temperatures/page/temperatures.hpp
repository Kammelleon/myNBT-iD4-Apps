// SPDX-License-Identifier: GPL-3.0-only
// two independent diagnostic channels alongside the shared engine temperature feed
#ifndef APPS_ENGINE_TEMPERATURES_TEMPERATURES_HPP
#define APPS_ENGINE_TEMPERATURES_TEMPERATURES_HPP
#include "platform/sport-page/sport-page.hpp"
#if defined STYLE_CLASSIC
#include "platform/sport-page/styled_screen.hpp"
#endif
#include "apps/engine-temperatures/style.hpp"
#include "apps/engine-temperatures/page/channels.hpp"
#include "apps/engine-temperatures/home.h"

namespace sport_page {
#if defined STYLE_CLASSIC
class Temperatures : public StyledScreen<ThermalPanel> {
#else
class Temperatures : public Screen {
    static void show(const ThermalPanel& panel, unsigned* ids) { copy(panel, ids); }
public:
    unsigned first() const { return ThermalPanel::start; }
    unsigned count() const { return ThermalPanel::count; }
private:
#endif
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
    // a rejected channel is asked again before the reader's ten-second idle exit, which would cost a start
    enum { rejectedRetryMs = 8000 };
    Reply replies[2];
    TempChannels channels;
    Sample samples[2];
    unsigned refused;
    uint64_t now_ms;
    ThermalPanel panel;

public:
    Temperatures() : panel(false) { enter(); }
    unsigned readings() const { return SPORT_COOLANT | SPORT_OIL; }

    void enter() {
        channels.load(TEMP_CHANNELS);
        refused = channels.absent();
        replies[0] = replies[1] = Reply();
        samples[0] = samples[1] = Sample();
        panel.reset();
        now_ms = 0;
    }

    void units(const units::Choice& choice) { panel.fahrenheit = choice.fahrenheit; }

    // the install's channels file in place of the built-in table; for tests and enter()
    void useChannels(const TempChannels& table) {
        channels = table;
        refused = channels.absent();
    }

    unsigned wantedDids(uint64_t now) const {
        unsigned mask = 0;
        for (unsigned i = 0; i < 2; ++i)
            if (!recent(now, replies[i].stamp, replies[i].rejected ? rejectedRetryMs : 2001)) mask |= 1u << i;
        return mask & ~refused;
    }

    void didRefused(unsigned i) {
        if (i > 1) return;
        refused |= 1u << i;
        samples[i] = Sample();
        if (i) panel.gearboxRate(Sample());
        char message[32];
        snprintf(message, sizeof message, "%04X refused", channels.did(i));
        note(message);
    }

    void didReply(unsigned i, unsigned raw, uint64_t stamp) {
        if (i > 1 || (refused & (1u << i))) return;
        int degrees = 0;
        const bool fits = channels.degrees(i, raw, degrees);
        const bool valid = stamp && fits && degrees >= -40 && degrees <= (i ? 180 : 143);
        replies[i].record(channels.did(i), raw, stamp, degrees, valid);
        Sample value = {stamp, degrees};
        if (i && !recent(stamp, samples[i].stamp, 6001)) panel.gearboxRate(Sample());
        samples[i] = valid ? value : Sample();
        if (i) panel.gearboxRate(samples[i]);
    }

    void expire(uint64_t now) {
        now_ms = now;
        for (unsigned i = 0; i < 2; ++i)
            if (!recent(now, samples[i].stamp, 6001)) samples[i] = Sample();
        if (!samples[1].stamp) panel.gearboxRate(Sample());
    }

    void select(const SportData& data, unsigned* ids) {
        panel.engine(data, now_ms);
        panel.diagnostics(samples[0], samples[1]);
        show(panel, ids);
    }

    void blank(unsigned* ids) {
        ThermalPanel empty(panel.fahrenheit);
        empty.engine(SportData(), 0);
        empty.diagnostics(Sample(), Sample());
        show(empty, ids);
    }
};
}
#endif
