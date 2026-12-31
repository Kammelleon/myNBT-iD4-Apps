// SPDX-License-Identifier: GPL-3.0-only
// what CDS says about the gearbox and the parking brake; for the tests of the page
#ifndef APPS_XDRIVE_PAGE_TEST_MANUAL_CAR_HOST_HPP
#define APPS_XDRIVE_PAGE_TEST_MANUAL_CAR_HOST_HPP
#include "apps/xdrive/page/test_car_host.hpp"

enum { Info, Handbrake };
static const char* const Manual = "{\"info\":{\"numberOfGears\":6,\"numberOfCylinders\":4,\"fuelType\":4,"
                                  "\"gearboxType\":0,\"displacement\":2000}}";
enum { manual_units = 1 << Dsc | 1 << Lmv };

// DSC and the transfer case name themselves and the gearbox gets its time to do so
static inline void meet(XDrive& page, uint64_t at) {
    page.enter();
    page.expire(at);
    page.deliver(Info, Manual, at);
    assert(page.wantedDids(at) == identities);
    page.didReply(Dsc, 0x0F1BD0, at + 1);
    page.didReply(Lmv, 0x0F1480, at + 2);
    page.expire(at + 4001);
    assert(page.wantedDids(at + 4001) == 1u << Egs);
    page.expire(at + 4002);
    assert(page.wantedDids(at + 4002) == signals);
}

static void brake(XDrive& page, unsigned raw, uint64_t at) {
    char text[40];
    snprintf(text, sizeof text, "{\"parkingBrake\":%u}", raw);
    page.deliver(Handbrake, text, at);
}

static void confirm(XDrive& page, uint64_t at) {
    page.press(OffButton, at);
    assert(page.popup() == ask_popup);
    page.popupReady(ask_popup - 1, at);
    page.press(SwitchButton, at + 500);
}
#endif
