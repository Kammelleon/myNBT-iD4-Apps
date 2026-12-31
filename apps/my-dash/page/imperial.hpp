// SPDX-License-Identifier: GPL-3.0-only
// what the units change: psi, gallons, miles per gallon and the captions that name them
#ifndef APPS_MY_DASH_PAGE_IMPERIAL_HPP
#define APPS_MY_DASH_PAGE_IMPERIAL_HPP
#include "apps/my-dash/page/models.hpp"
#include "apps/my-dash/page/readings.hpp"

namespace dash {
inline double psi(double bar) { return bar * 14.5038; }
inline bool inGallons(const units::Choice& u) {
    return u.consumption == units::mpg_uk || u.consumption == units::mpg_us;
}
inline double gallon(const units::Choice& u) { return u.consumption == units::mpg_uk ? 4.54609 : 3.785411784; }
inline int volume(int litres, const units::Choice& u) { return inGallons(u) ? whole(litres / gallon(u)) : litres; }

// tenths of l/100 km as mpg or km/l, which have no top end for no fuel at all
inline int economy(int tenths, const units::Choice& u) {
    if (u.consumption == units::per_100km || tenths < 0) return tenths;
    const double by = inGallons(u) ? 100 * gallon(u) / 1.609344 : 100;
    return tenths ? clamp(whole(by * 100 / tenths), 0, 999) : 999;
}

// the rail in psi: a petrol's in whole psi, a diesel's in thousands with one decimal
inline void drawRailPsi(const State& s, Models& m, unsigned model, unsigned base, unsigned point, unsigned lead,
                        const Reading& r) {
    const double value = psi(r.value * 10);
    const int shown = clamp(whole(s.diesel ? value / 100 : value), 0, 3999);
    m.rail(model, base, s.diesel ? point : 0, lead, shown, r.fresh());
}

inline void drawCaptions(const State& s, Models& m) {
    const unsigned units = 8 * s.u.psi + 4 * s.u.fahrenheit + 2 * s.u.miles + s.diesel;
    m.at(M_UNITS) = UNITS + units;
    m.at(M_UNITS_SPLIT) = UNITS_SPLIT + units;
}

// a number with its unit for consumption, fuel flow, tank and range
inline void drawFuel(const State& s, Models& m) {
    const bool drinks = s.consumption10 >= 0, gallons = inGallons(s.u);
    const int in_units = !drinks ? 0 : s.moving ? economy(s.consumption10, s.u) : volume(s.consumption10, s.u);
    // tenths: the digit before the last carries the point
    const int c = clamp(in_units, 0, 999);
    const unsigned three = drinks && c >= 100;
    const unsigned ones = c / 10 % 10, tenths = c % 10;
    m.at(M_USE) = TENTHS + (!drinks ? 20 : three ? 22 + unsigned(c / 100) : 10 + ones);
    m.at(M_USE+1) = TENTHS + (!drinks ? 21 : three ? 10 + ones : tenths);
    m.at(M_USE+2) = TENTHS + (three ? tenths : 21);
    const unsigned width = !drinks ? 0 : three ? 2 : 1;
    const bool other = s.moving ? s.u.consumption != units::per_100km : gallons;
    const unsigned word = !s.moving ? 6 : s.u.consumption == units::km_per_litre ? 3 : 0;
    m.at(M_USE_UNIT) = width + (other ? USE_IMPERIAL + word : USE_UNIT + (s.moving ? 0u : 3u));
    const int tank = volume(s.tank.value, s.u);
    m.at(M_TANK) = gallons ? TANK_GAL + (s.tank.stamp ? clamp(tank, 0, GALLONS - 1) : int(GALLONS)) :
        TANK + (s.tank.stamp ? clamp(tank, 0, 70) : 71);
    // 2 litres a segment, 60 in all; anything above empty lights one
    const int parts = s.tank.stamp ? clamp((s.tank.value + 1) / 2, 0, 30) : 0;
    m.at(M_TANK_BAR) = TANK_BAR + parts;
    const int range = s.u.miles ? units::mph(s.range.value) : s.range.value;
    m.digits(M_RANGE, WHITE44, 0, 3, 0, clamp(range, 0, 999), s.range.stamp != 0);
}
}
#endif
