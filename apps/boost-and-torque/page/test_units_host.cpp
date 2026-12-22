// SPDX-License-Identifier: GPL-3.0-only
// all styles keep the physical scales as the displayed units change
#include "apps/boost-and-torque/page/test_record_helpers.hpp"

using namespace page_test;

int main() {
    units::Car car = {1, 1, 1, 1, 3, true};
    const Line pressure = line(boost_sample), moment = line(torque_sample);
    const Display metric = select(pressure, moment, now_ms, units::resolve(units::metric, car));
    const Display imperial = select(pressure, moment, now_ms, units::resolve(units::imperial, car));
    const Display mixed = select(pressure, moment, now_ms, units::resolve(units::automatic, car));
    const unsigned p = metric.dials[boost].lit, t = metric.dials[torque].lit;
    expect(metric.dials[boost], p, 53);
    expect(metric.dials[torque], t, 387);
    expect(imperial.dials[boost], p, 77);
    expect(imperial.dials[torque], t, 285);
    expect(mixed.dials[boost], p, 77);
    expect(mixed.dials[torque], t, 387);
    car.pressure = 1;
    car.torque = 2;
    const Display other = select(pressure, moment, now_ms, units::resolve(units::automatic, car));
    expect(other.dials[boost], p, 53);
    expect(other.dials[torque], t, 285);
    const units::Choice us = units::resolve(units::imperial, car);
    const Display negative = select(line("0 50000 4864 50000 25600\n"), line("0 50000 -12\n"), now_ms, us);
    expect(negative.dials[boost], 0, -90);
    expect(negative.dials[torque], 0, -9);
    const Display huge = select(line(""), line("0 50000 2000\n"), now_ms, us);
    expect(huge.dials[torque], Display::steps, 1475);
}
