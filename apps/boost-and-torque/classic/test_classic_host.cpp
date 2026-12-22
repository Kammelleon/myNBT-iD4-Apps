// SPDX-License-Identifier: GPL-3.0-only
// verify both pairs of gauges and the words sent with live, missing and negative readings
#include "apps/boost-and-torque/classic/classic.hpp"
#include <assert.h>

using namespace page_values;

static Display render(const Dial& pressure, const Dial& moment, const units::Choice& units) {
    Display d;
    d.dials[boost] = pressure;
    d.dials[torque] = moment;
    d.render(units);
    return d;
}

static void words(const Display& d, const char* const* expected) {
    for (unsigned i = 0; i < Display::words; ++i) {
        assert(Display::model(Display::images + i) == 67 + i);
        assert(!strcmp(d.value(Display::images + i).text, expected[i]));
    }
}

static void pointers(const Display& d, int pressure, int moment) {
    for (unsigned split = 0; split < 2; ++split) {
        const unsigned base = 55000 + split * 100, start = split * 18;
        assert(d.value(start).image == base && d.value(start + 1).image == base);
        for (unsigned j = 0; j < 16; ++j) {
            const int lit = j < 8 ? pressure : moment;
            const int sector = j % 8, steps = lit - sector * 6;
            const unsigned state = steps <= 0 ? 0 : steps > 6 ? 7 : steps;
            const unsigned image = !lit && !sector ? base + 65 : base + 1 + sector * 8 + state;
            assert(d.value(start + 2 + j).image == image);
        }
    }
}

static void scales() {
    const Dial boost_bar = {128, 31, true}, torque_nm = {520, 31, true};
    const Dial boost_psi = {186, 31, true}, torque_lb_ft = {384, 31, true};
    const units::Car car = {1, 1, 1, 2, 1, true};
    const Display metric = render(boost_bar, torque_nm, units::resolve(units::metric, car));
    const char* const bar[] = {"0", "0.5", "1", "1.5", "2", "0", "200", "400", "600", "800",
                               "1.28", "520", "bar", "Nm", "Boost", "Torque"};
    words(metric, bar);
    pointers(metric, 31, 31);
    const Display imperial = render(boost_psi, torque_lb_ft, units::resolve(units::imperial, car));
    const char* const psi[] = {"0", "8", "16", "24", "32", "0", "150", "300", "450", "600",
                               "18.6", "384", "psi", "lb-ft", "Boost", "Torque"};
    words(imperial, psi);
    pointers(imperial, 28, 31);
    const Display mixed = render(boost_bar, torque_lb_ft, units::resolve(units::automatic, car));
    for (unsigned i = 0; i < Display::words; ++i) {
        const bool pressure = i < 5 || i == Display::pressure || i == Display::boost_unit;
        assert(!strcmp(mixed.texts[i], pressure ? bar[i] : psi[i]));
    }
    pointers(mixed, 31, 31);
    const unsigned unit = Display::images + Display::torque_unit;
    assert(metric.value(unit) != mixed.value(unit));
}

static void limits() {
    const Dial vacuum_bar = {-62, 0, true}, negative_nm = {-999, 0, true};
    const Display metric = render(vacuum_bar, negative_nm, units::metric_units());
    assert(!strcmp(metric.texts[Display::pressure], "-0.62") && !strcmp(metric.texts[Display::moment], "-999"));
    pointers(metric, 0, 0);
    const units::Choice us = units::resolve(units::imperial, units::Car());
    const Dial vacuum_psi = {-90, 0, true}, negative_lb_ft = {-737, 0, true};
    const Display low = render(vacuum_psi, negative_lb_ft, us);
    assert(!strcmp(low.texts[Display::pressure], "-9.0") && !strcmp(low.texts[Display::moment], "-737"));
    pointers(low, 0, 0);
    const Display stale = render(Dial(), Dial(), us);
    assert(!strcmp(stale.texts[Display::pressure], "-") && !strcmp(stale.texts[Display::moment], "-"));
    pointers(stale, -1, -1);
    const Dial high_psi = {742, 48, true}, high_lb_ft = {1475, 48, true};
    const Display high = render(high_psi, high_lb_ft, us);
    assert(!strcmp(high.texts[Display::pressure], "74.2") && !strcmp(high.texts[Display::moment], "1475"));
    pointers(high, 48, 48);
}

int main() {
    scales();
    limits();
    puts("Classic gauges and units passed");
}
