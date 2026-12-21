// SPDX-License-Identifier: GPL-3.0-only
// sample records and a missed glyph in the bar design
#include "apps/boost-and-torque/page/test_record_helpers.hpp"
#include "apps/boost-and-torque/page/shown_dials.hpp"

using namespace page_test;

int main() {
    const Line pressure = line("1 50000 29184 50000 25600\n");
    const Line moment = line("2 50000 520\n");
    const Display metric = select(pressure, moment, now_ms);
    expect(metric.dials[boost], 31, 128);
    expect(metric.dials[torque], 31, 520);
    units::Choice mixed = units::metric_units();
    mixed.psi = true;
    const Display both = select(pressure, moment, now_ms, mixed);
    expect(both.dials[boost], 31, 186);
    expect(both.dials[torque], 31, 520);
    assert(both.ids[0] == 55001 && both.ids[1] == 55005 && both.ids[22] == 55178);
    Shown shown;
    Changes sent = shown.compare(metric);
    shown.record(metric, sent, sent);
    sent = shown.compare(both);
    assert(sent.images[18] && !sent.images[2] && !sent.images[43]);
    Changes delivered = sent;
    delivered.images[18] = false;
    shown.record(both, sent, delivered);
    assert(shown.compare(metric).images[18] && !shown.complete(both));
    const Display stale = select(pressure, moment, now_ms+2001);
    expect(stale.dials[boost], 0, 0, false);
    expect(stale.dials[torque], 0, 0, false);
}
