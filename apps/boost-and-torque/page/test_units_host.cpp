// SPDX-License-Identifier: GPL-3.0-only
// the dials in psi and lb-ft: digits converted, blades on their bar and Nm scales, captions and scales relabelled
#include "apps/boost-and-torque/page/test_record_helpers.hpp"
#include <stdio.h>

using namespace page_test;

int main() {
    units::Choice imperial = units::metric_units();
    imperial.psi = imperial.pound_feet = true;
    const Display reading = select(line(boost_sample), line(torque_sample), now_ms, imperial);
    // 0.53 bar is 7.7 psi and 387 Nm 285 lb-ft, with the blades where the metric values put them
    expect(reading.dials[boost], 13, 77);
    expect(reading.dials[torque], 23, 285);
    const Display negative = select(line("0 50000 4864 50000 25600\n"), line("0 50000 -12\n"), now_ms, imperial);
    expect(negative.dials[boost], 0, -90);
    expect(negative.dials[torque], 0, -9);
    const Display huge = select(line(""), line("0 50000 2000\n"), now_ms, imperial);
    expect(huge.dials[torque], 48, 1475);
    assert(reading.ids[0] == 55001 && reading.ids[1] == 55003);
    assert(reading.ids[35] == 55075 && reading.ids[36] == 55075 && reading.ids[37] == 55080);
    assert(negative.ids[40] == 55078 && negative.ids[41] == 55080);
    imperial.pound_feet = false;
    const Display mixed = select(line("1 50000 0 50000 65535\n"), line(torque_sample), now_ms, imperial);
    assert(mixed.ids[0] == 55001 && mixed.ids[1] == 55002);
    expect(mixed.dials[boost], 0, -371);
    assert(mixed.ids[45] == 55078 && mixed.ids[46] == 55080);
    const Display metric = display("1 50000 29184 50000 25600\n", "1 50000 520\n");
    expect(metric.dials[boost], 31, 128);
    expect(metric.dials[torque], 31, 520);
    assert(metric.ids[0] == 55000 && metric.ids[1] == 55002);
    assert(metric.ids[26] == 55076 && metric.ids[27] == 55070 && metric.ids[28] == 55069 && metric.ids[29] == 55080);
    assert(metric.ids[22] == 55073 && metric.ids[23] == 55070 && metric.ids[24] == 55068);
    for (unsigned i = 0; i < 8; ++i) {
        const unsigned expected[] = {55011, 55019, 55027, 55035, 55043, 55045, 55052, 55060};
        assert(metric.ids[2+i] == expected[i] && metric.ids[10+i] == expected[i]);
    }
    puts("Boost and Torque in psi and lb-ft passed");
    return 0;
}
