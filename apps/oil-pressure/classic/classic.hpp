// SPDX-License-Identifier: GPL-3.0-only
// the pressure on a factory-style gauge, with its extremes, the oil's temperature and the engine speed in rows
#ifndef APPS_OIL_PRESSURE_CLASSIC_CLASSIC_HPP
#define APPS_OIL_PRESSURE_CLASSIC_CLASSIC_HPP
#include "apps/oil-pressure/oil/oil.hpp"
#include "platform/sport-page/classic.hpp"

namespace sport_page {
// layout.py places the words in this order
struct Models : ClassicSet<31, 51, 23> {
    enum { rule = 63533, rows = 4 };
    enum Word { marks, value = 5, unit, names, values = names + rows, row_units = values + rows,
                state = row_units + rows, aim_name, aim_value, aim_unit };
    // three images of a sector of the gauge: nothing, then each of its two segments in red
    enum { aims = 55066, segments = 2 * dial::sectors, blades_each = dial::count / segments };

    void pressure(unsigned index, const oil::Value& v, bool imperial) {
        if (imperial) whole(index, oil::Scale::psi(v.number), v.valid);
        else fraction(index, (v.number + 5) / 10, v.valid, 1);
    }

    void row(unsigned i, const char* name, const char* unit_name) {
        word(names + i, name);
        word(row_units + i, unit_name);
    }

    void select(const oil::View& v, const units::Choice& u) {
        static const char* const states[oil::View::states] = {"", "No engine set", "Waiting", "Engine off", ""};
        const char* const unit_name = u.psi ? "psi" : "bar";
        at(31) = 55000;
        gauge(32, 55001, oil::Scale(u.psi).level(v.now, dial::count), v.now.valid);
        for (unsigned i = 0; i < rows; ++i) at(40 + i) = rule;
        const unsigned tile = oil::Scale(u.psi).tile(v.state == oil::View::running ? v.aim : oil::Value(), dial::count);
        for (unsigned i = 0; i < dial::sectors; ++i) {
            const unsigned segment = tile ? (tile - 1) / blades_each : unsigned(segments);
            at(44 + i) = aims + 3 * i + (segment / 2 == i ? segment % 2 + 1 : 0);
        }
        const int end = u.psi ? oil::Scale::psi_end : oil::Scale::bar_end / 100;
        for (int i = 0; i < 5; ++i) whole(marks + i, end * i / 4, true);
        pressure(value, v.now, u.psi);
        word(unit, unit_name);
        row(0, "Lowest", unit_name);
        row(1, "Highest", unit_name);
        row(2, "Engine oil", u.fahrenheit ? "\xB0" "F" : "\xB0" "C");
        row(3, "Engine speed", "rpm");
        pressure(values, v.lowest, u.psi);
        pressure(values + 1, v.highest, u.psi);
        whole(values + 2, u.fahrenheit ? units::fahrenheit(v.celsius.number) : v.celsius.number, v.celsius.valid);
        whole(values + 3, v.rpm.number, v.rpm.valid);
        word(state, states[v.state]);
        word(aim_name, "Target");
        const oil::Value none = {0, true};
        pressure(aim_value, v.state == oil::View::running && v.aim.valid ? v.aim : none, u.psi);
        word(aim_unit, unit_name);
    }
};
}
#endif
