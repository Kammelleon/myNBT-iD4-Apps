// SPDX-License-Identifier: GPL-3.0-only
// the dials in psi and lb-ft: digits converted, needles on their bar and Nm scales, captions and scales relabelled
#include "apps/boost-and-torque/page/test_record_helpers.hpp"
#include "apps/boost-and-torque/page/unit_labels.hpp"
#include <stdio.h>

using namespace page_test;

int main() {
    units::Choice imperial = units::metric_units();
    imperial.psi = imperial.pound_feet = true;
    const Display reading = select(line(boost_sample), line(torque_sample), now_ms, imperial);
    // 0.53 bar is 7.7 psi and 387 Nm 285 lb-ft, with the needles where the metric values put them
    expect(reading.dials[boost], 55011, "7.7");
    expect(reading.dials[torque], 55024, "285");
    const Display negative = select(line("0 50000 4864 50000 25600\n"), line("0 50000 -12\n"), now_ms, imperial);
    expect(negative.dials[boost], 55000, "-9.0");
    expect(negative.dials[torque], 55000, "-9");
    const Display huge = select(line(""), line("0 50000 2147483647\n"), now_ms, imperial);
    expect(huge.dials[torque], 55040, "1583983938");
    const Labels metric = unit_labels(units::metric_units()), shown = unit_labels(imperial);
    assert(!strcmp(metric.text[0], "Boost (bar)") && !strcmp(metric.text[6], "2") && !strcmp(metric.text[11], "640"));
    assert(!strcmp(shown.text[0], "Boost (psi)") && !strcmp(shown.text[1], "Torque (lb-ft)"));
    assert(!strcmp(shown.text[4], "14.5") && !strcmp(shown.text[11], "472"));
    puts("Boost and Torque in psi and lb-ft passed");
    return 0;
}
