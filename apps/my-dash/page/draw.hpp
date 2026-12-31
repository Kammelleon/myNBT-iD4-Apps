// SPDX-License-Identifier: GPL-3.0-only
// the panel from one state
#ifndef APPS_MY_DASH_PAGE_DRAW_HPP
#define APPS_MY_DASH_PAGE_DRAW_HPP
#include "apps/my-dash/page/imperial.hpp"

namespace dash {
inline void drawBoost(const State& s, Models& m) {
    const Reading* r = s.r;
    const bool air = r[ambient].fresh(), now = air && r[boost].fresh(), aim = air && r[target].fresh();
    const double bar = now ? (r[boost].value - r[ambient].value) / 1000 : 0;
    const double goal = aim ? (r[target].value - r[ambient].value) / 1000 : 0;
    // whole psi, or bar with two decimals
    const bool dot = !s.u.psi;
    const double by = s.u.psi ? psi(1) : 100;
    m.pressed(M_BOOST, WHITE70, LEAD70, whole(bar * by), dot, now);
    m.pressed(M_BOOST_TARGET, GRAY22, LEAD22, whole(goal * by), dot, aim);
    const double full = s.diesel ? 2.5 : 1;  // bar over the air pressure at the end of the bar
    m.bar(M_BOOST_BAR, BOOST_BAR, 40, bar / full, now);
    m.bar(M_BOOST_BAR_SPLIT, BOOST_BAR_SPLIT, 20, bar / full, now);
    // one segment stays where the bar has been, until two seconds are over or the bar reaches it again
    const int top = now && s.peak_ms ? clamp(whole((s.peak - r[ambient].value) / 1000 / full * 40), 0, 40) : 0;
    m.at(M_PEAK) = PEAK + (top > clamp(whole(bar / full * 40), 0, 40) ? top : 0);
    m.marker(M_BOOST_MARK, BOOST_MARK, goal / full, aim, 100);
    m.marker(M_BOOST_MARK_SPLIT, BOOST_MARK_SPLIT, goal / full, aim);
}

// a diesel's rail needs a fourth digit
inline void drawRail(const State& s, Models& m) {
    const Reading* r = s.r;
    // the tables give the rail in MPa
    const int most = s.diesel ? 3999 : 999;
    const int is = clamp(whole(r[rail].value * 10), 0, most), aim = clamp(whole(r[rail_target].value * 10), 0, most);
    m.rail(M_RAIL, WHITE32, 0, LEAD32, is, r[rail].fresh());
    m.rail(M_RAIL_TARGET, GRAY18, 0, LEAD18, aim, r[rail_target].fresh());
    if (s.u.psi) {
        drawRailPsi(s, m, M_RAIL, WHITE32, WHITE32_POINT, LEAD32, r[rail]);
        drawRailPsi(s, m, M_RAIL_TARGET, GRAY18, GRAY18_POINT, LEAD18, r[rail_target]);
    }
    const double full = s.diesel ? 250 : 20;
    m.bar(M_RAIL_BAR, SLIM_BAR, 24, r[rail].value / full, r[rail].fresh());
    m.marker(M_RAIL_MARK, SLIM_MARK, r[rail_target].value / full, r[rail_target].fresh());
}

inline void drawMixture(const State& s, Models& m) {
    const Reading* r = s.r;
    drawRail(s, m);

    // petrol 0.70 to 1.30, stoichiometric in the middle; a diesel runs lean, 1 to 5
    // a diesel on overrun reads past the three digits
    const bool mixed = r[lambda].fresh() && r[lambda].value < 9.995;
    m.digits(M_LAMBDA, WHITE32, WHITE32_DOT, 3, 2, clamp(whole(r[lambda].value * 100), 0, 999), mixed);
    const int mix = r[lambda_target].fresh() ? clamp(whole(r[lambda_target].value * 100), 60, 150) - 60 : 91;
    // a diesel's table has no lambda target: blank, not a dash
    m.at(M_LAMBDA_TARGET) = LAMBDA_TARGETS + (s.diesel ? 92 : mix);
    const double low = s.diesel ? 1 : 0.7, span = s.diesel ? 4 : 0.6;
    // a fuel cut fills the bar, a standing engine reads the same but leaves it empty
    m.bar(M_LAMBDA_BAR, SLIM_BAR, 24, (r[lambda].value - low) / span, r[lambda].fresh() && (mixed || s.runs));
    m.marker(M_LAMBDA_MARK, SLIM_MARK, (r[lambda_target].value - 0.7) / 0.6, r[lambda_target].fresh());
}

// whole grams in the place of the oil pressure, the bar ends at 40 g
inline void drawSoot(const Reading& r, Models& m) {
    const int grams = clamp(whole(r.value), 0, 99);
    m.at(M_PRESSURE) = PRESSURE_WHOLE + (r.fresh() ? grams : 100);
    m.bar(M_PRESSURE_BAR, SLIM_BAR, 24, r.value / 40, r.fresh());
    m.at(M_PRESSURE_MARK) = PRESSURE_TARGETS + PRESSURE_FULL + 2;
}

inline void drawPressure(const State& s, Models& m) {
    const Reading* r = s.r;
    if (s.diesel) {
        drawSoot(r[pressure], m);
        return;
    }
    // absolute in hPa, shown over the air pressure like any gauge; the bar ends at 6 bar
    const bool air = r[ambient].fresh(), oiled = air && r[pressure].fresh(),
               wants = air && r[pressure_target].fresh();
    const double oil_bar = oiled ? (r[pressure].value - r[ambient].value) / 1000 : 0;
    // shortcut: whole psi ends at 99 (6.8 bar), more images when an engine runs higher
    m.at(M_PRESSURE) = s.u.psi ? PRESSURE_WHOLE + (oiled ? clamp(whole(psi(oil_bar)), 0, 99) : 100) :
        PRESSURE_TENTHS + (oiled ? clamp(whole(oil_bar * 10), 0, 99) : 100);
    m.bar(M_PRESSURE_BAR, SLIM_BAR, 24, oil_bar / 6, oiled);
    // the number and its mark on the bar in one image, like the coolant's
    const int aim = clamp(whole((r[pressure_target].value - r[ambient].value) / 100), 0, PRESSURE_FULL);
    m.at(M_PRESSURE_MARK) = !wants ? PRESSURE_TARGETS + PRESSURE_FULL + 1 :
        (s.u.psi ? PRESSURE_TARGETS_PSI : PRESSURE_TARGETS) + aim;
}

inline void drawTemperatures(const State& s, Models& m) {
    const Reading* r = s.r;
    m.temperature(M_OIL, OIL_BAR, s.engine_oil, s.has_oil, OIL_HOT, s.u.fahrenheit);
    m.temperature(M_COOLANT, COOLANT_BAR, s.water, s.has_water, COOLANT_HOT, s.u.fahrenheit);
    // the number and its mark on the bar in one image
    const unsigned aim = (s.u.fahrenheit ? WATER_TARGET_F : WATER_TARGET) + (r[water_target].fresh() ?
        clamp(whole(r[water_target].value), WATER_LOW, WATER_HIGH) - WATER_LOW : WATER_HIGH + 1 - WATER_LOW);
    m.at(M_WATER_TARGET) = s.diesel ? unsigned(NO_WATER_TARGET) : aim;
    const int air = whole(r[charge].value), inside = whole(s.cabin10.value / 10.0);
    if (s.manual) {
        m.chargeAir(M_GEARBOX, air, r[charge].fresh(), s.u.fahrenheit);
        m.at(M_CHARGE) = LINES;
        m.degrees(M_CABIN, inside, s.cabin10.stamp != 0, s.u.fahrenheit);
        return;
    }
    m.temperature(M_GEARBOX, GEARBOX_BAR, whole(r[gearbox].value), r[gearbox].fresh(), GEARBOX_HOT,
                  s.u.fahrenheit);
    m.degrees(M_CHARGE, air, r[charge].fresh(), s.u.fahrenheit);
    m.degrees(M_CABIN, inside, s.cabin10.stamp != 0, s.u.fahrenheit);
}

inline void draw(const State& s, Models& m) {
    const Reading* r = s.r;
    m.at(M_BACKDROP) = s.diesel ? (s.manual ? DIESEL_MANUAL : DIESEL) : s.manual ? BACKDROP_MANUAL : BACKDROP;
    m.at(M_SPLIT) = s.diesel ? (s.manual ? DIESEL_SPLIT_MANUAL : DIESEL_SPLIT) : s.manual ? SPLIT_MANUAL : SPLIT;
    drawBoost(s, m);
    drawMixture(s, m);
    drawPressure(s, m);
    drawTemperatures(s, m);
    drawFuel(s, m);
    drawCaptions(s, m);
    m.at(M_BATTERY) = PERCENT + (s.percent.stamp ? s.percent.value : 101);
    const int tenths = r[volts].fresh() ? clamp(whole(r[volts].value * 10), VOLTS_LOW, VOLTS_HIGH) : VOLTS_HIGH + 1;
    m.at(M_VOLTS) = VOLTS + tenths - VOLTS_LOW;
    m.at(M_DRIVE) = s.has_drive ? DRIVE + s.drive_icon : unsigned(NO_DRIVE);
    m.at(M_FLAP) = s.has_mhd ? FLAP + s.flap_icon : unsigned(NO_FLAP);
    m.at(M_MAPS) = s.has_mhd && (!s.one_map || s.map_icon == 9) ? MAPS + s.map_icon : unsigned(NO_DRIVE);
    m.at(M_COOLING) = s.has_cooling ? COOLING + s.cooling_icon : unsigned(NO_DRIVE);
}
}
#endif
