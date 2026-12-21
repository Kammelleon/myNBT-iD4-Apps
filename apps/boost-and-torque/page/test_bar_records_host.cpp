// SPDX-License-Identifier: GPL-3.0-only
// real record parsing through bar selection and a partially delivered number
#define DESIGN_BARS
#include "apps/boost-and-torque/page/test_record_helpers.hpp"
#include "apps/boost-and-torque/page/shown_dials.hpp"
#include "apps/boost-and-torque/bars/bars.hpp"

using namespace page_test;

int main() {
    const Line pressure = line("1 50000 29184 50000 25600\n");
    const Line moment = line("2 50000 520\n");
    const Display metric = select(pressure, moment, now_ms);
    expect(metric.dials[boost], 55026, "1.28");
    expect(metric.dials[torque], 55026, "520");
    units::Choice mixed = units::metric_units();
    mixed.psi = true;
    const Display both = select(pressure, moment, now_ms, mixed);
    expect(both.dials[boost], 55026, "18.6");
    expect(both.dials[torque], 55026, "520");
    bars::Row row;
    row.value(both.dials[boost].text, false, mixed.psi);
    assert(row.ids[16] == 55141 && row.ids[17] == 55160 && row.ids[18] == 55168 && row.ids[20] == 55178);
    Shown shown;
    shown.accept(metric, shown.compare(metric));
    shown.forget(shown.compare(both), Changes());
    assert(shown.compare(metric).texts[boost] && !shown.compare(metric).texts[torque]);
    const Display stale = select(pressure, moment, now_ms+2001);
    expect(stale.dials[boost], 55000, "--");
    expect(stale.dials[torque], 55000, "--");
}
