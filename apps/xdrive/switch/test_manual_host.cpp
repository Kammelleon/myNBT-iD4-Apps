// SPDX-License-Identifier: GPL-3.0-only
// whole runs in a car with a manual gearbox, whose gearbox address stays silent
#include "apps/xdrive/switch/test_car_host.hpp"

static bool manual(const char* expected, bool on, unsigned writes) { return run(expected, on, writes, 5000, true); }

static void standing(uint8_t function, uint8_t request) {
    park(function, request);
    car.silent_unit = gearbox;
    car.gear = 0;
}

int main() {
    // nobody asks the silent address, so no late answer can come
    standing(1, 0x20);
    assert(manual("done", false, 1) && manual("already", false, 1));
    assert(manual("done", true, 2));
    standing(1, 0x20);
    car.speed = 1;
    assert(manual("blocked-moving", false, 0));
    standing(1, 0x20);
    car.service_flags = 0x20;
    assert(manual("blocked-transfer-case-protected", false, 0));
    standing(1, 0x20);
    car.dsc = 0x0F2100;
    assert(manual("unsupported", false, 0));
    // the page takes the parking brake back while the last question is open
    standing(1, 0x20);
    car.cancel_at_speed = true;
    assert(manual("cancelled", false, 0));
    standing(1, 0x20);
    car.silent_unit = transfer_case;
    assert(!manual("no-answer", false, 0));
    // the same car without the page's word for it is asked for its gearbox and left alone
    standing(1, 0x20);
    assert(!run("no-answer", false, 0));
    puts("switching runs in a manual car passed");
    fflush(stdout);
    _exit(0);
}
