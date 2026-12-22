// SPDX-License-Identifier: GPL-3.0-only
// motion, peaks and controls in every unit mode
#define STYLE_GAUGES
#include "apps/g-force/page/page.hpp"
#include <assert.h>

using namespace sport_page;
const Files sport_page::files =
    SPORT_PAGE_FILES(".", "force.so", "want", "did", "loaded", "page.log", "reader", "force");

static void directions() {
    assert(compass::direction(0, 1000) == 18 && compass::direction(-1000, 0) == 36);
    assert(compass::direction(0, -1000) == 54 && compass::direction(420, 180) == 5);
    unsigned tiles[21];
    compass::dot(tiles, 2000, 2000, true);
    assert(tiles[6] == 55165 + 20);
    for (int blade = 0; blade < 72; ++blade) {
        int lit = 0;
        for (int sector = 0; sector < 6; ++sector) {
            const int state = compass::arc(sector, blade) - 55002 - 27*sector;
            for (int i = 0; i < 12; ++i) lit += abs(i - (state-8)) <= 7;
        }
        assert(lit == 15);
    }
}

static Meter shown(Force& screen, uint64_t ms = 100) {
    Meter view;
    screen.expire(ms);
    screen.select(SportData(), view.ids);
    return view;
}

static void axes() {
    Force screen;
    Meter blank;
    screen.blank(blank.ids);
    Meter view = shown(screen);
    assert(!memcmp(view.ids, blank.ids, sizeof view.ids));
    assert(view.at(230) == 55616 && view.at(233) == 55616 && view.at(236) == 55632);
    screen.deliver(0, "{\"acceleration\":{\"lateral\":4.12,\"longitudinal\":-1.77}}", 100);
    view = shown(screen, 1600);
    assert(view.at(207) == compass::arc(5, 5) && view.at(202) == compass::arc(0, 5));
    assert(view.at(219) == 55165 + 3*21 + 4);
    assert(view.at(229) == 55618 && view.at(230) == 55610 && view.at(231) == 55608);
    assert(view.at(240) == 55624 && view.at(246) == 55630);
    const units::Car car = {2, 2, 1, 1, 1, true};
    for (int mode = 0; mode < units::modes; ++mode) {
        screen.units(units::resolve(units::Mode(mode), car));
        const Meter same = shown(screen, 1600);
        assert(!memcmp(view.ids, same.ids, sizeof view.ids));
    }
    view = shown(screen, 1601);
    assert(view.at(230) == 55616 && view.at(233) == 55616);
    for (unsigned i = 202; i < 229; ++i) assert(view.at(i) == blank.at(i));
    screen.deliver(0, "{\"acceleration\":{\"lateral\":-19.614,\"longitudinal\":9.807}}", 100);
    view = shown(screen);
    assert(view.at(205) == compass::arc(3, 41));
    assert(view.at(235) == 55652 && view.at(241) == 55651);
    screen.deliver(0, "{\"acceleration\":{\"lateral\":19.615,\"longitudinal\":-19.615}}", 100);
    view = shown(screen);
    assert(view.at(230) == 55616 && view.at(233) == 55616 && view.at(240) == 55624 && view.at(246) == 55630);
    screen.deliver(0, "{\"acceleration\":{\"lateral\":0.19,\"longitudinal\":0}}", 100);
    assert(shown(screen).at(202) == 55002 && shown(screen).at(218) == 55386);
    screen.deliver(0, "{\"acceleration\":{\"lateral\":null,\"longitudinal\":1}}", 100);
    assert(shown(screen).at(230) == 55616 && shown(screen).at(232) == 55618);
    screen.enter();
    view = shown(screen);
    assert(view.at(233) == 55616 && view.at(235) == 55652 && view.at(241) == 55651);
    assert(view.at(240) == 55624 && view.at(246) == 55630);
}

static void controls() {
    Force screen;
    screen.deliver(1, "{\"acceleratorPedal\":{\"position\":100,\"ecoPosition\":3}}", 100);
    screen.deliver(2, "{\"steeringWheel\":{\"angle\":-35.5,\"speed\":7,\"error\":0}}", 100);
    screen.deliver(3, "{\"brakeContact\":-2}", 100);
    Meter view = shown(screen, 1600);
    assert(view.at(247) == 55654 && view.at(248) == 55654 && view.at(249) == 55655 && view.at(253) == 55696);
    assert(view.at(250) == 55660 && view.at(251) == 55657 && view.at(252) == 55665);
    // the car counts degrees to the left
    assert(view.at(256) == 55733 && view.at(254) == 55715 && view.at(255) == 55730);
    view = shown(screen, 1601);
    assert(view.at(247) == 55664 && view.at(250) == 55664 && view.at(255) == 55728);
    assert(view.at(253) == 55666 && view.at(254) == 55712 && view.at(256) == 55731);
    screen.deliver(2, "{\"steeringWheel\":{\"angle\":999,\"error\":0}}", 100);
    assert(shown(screen).at(254) == 55697 && shown(screen).at(256) == 55732);
    screen.deliver(1, "{\"acceleratorPedal\":{\"position\":45}}", 100);
    screen.deliver(3, "{\"brakeContact\":0}", 100);
    assert(shown(screen).at(253) == 55680 && shown(screen).at(255) == 55729);
    const char* wheel[] = {"{\"steeringWheel\":{\"angle\":1,\"error\":1}}", "{\"steeringWheel\":{\"angle\":1}}",
                           "{\"steeringWheel\":{\"angle\":-1000,\"error\":0}}", 0};
    for (unsigned i = 0; i < 4; ++i) {
        screen.deliver(2, wheel[i], 100);
        assert(shown(screen).at(250) == 55664 && shown(screen).at(254) == 55712);
    }
    const char* bad[] = {"-1", "101", "1.5", "null"};
    for (unsigned i = 0; i < 4; ++i) {
        char text[80];
        snprintf(text, sizeof text, "{\"acceleratorPedal\":{\"position\":%s}}", bad[i]);
        screen.deliver(1, text, 100);
        assert(shown(screen).at(247) == 55664);
    }
    screen.deliver(3, "{\"brakeContact\":2147483648}", 100);
    assert(shown(screen).at(255) == 55728);
    screen.deliver(3, "{\"brakeContact\":0.5}", 100);
    assert(shown(screen).at(255) == 55728);
}

int main() {
    directions();
    axes();
    controls();
}
