// SPDX-License-Identifier: GPL-3.0-only
// motion, peaks and controls in every unit mode
#include "apps/g-force/page/page.hpp"
#include <assert.h>

using namespace sport_page;
const Files sport_page::files =
    SPORT_PAGE_FILES(".", "force.so", "want", "did", "loaded", "page.log", "reader", "force");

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
    assert(view.at(210) == 55169 && view.at(215) == 55169 && view.at(220) == 55182);
    screen.deliver(0, "{\"acceleration\":{\"lateral\":4.12,\"longitudinal\":-1.77}}", 100);
    view = shown(screen, 1600);
    assert(view.at(201) == 55001 && view.at(202) == 55029 && view.at(203) == 55043 && view.at(204) == 55067);
    assert(view.at(207) == 55159 && view.at(208) == 55171 && view.at(209) == 55163 && view.at(210) == 55161);
    assert(view.at(211) == 55200 && view.at(216) == 55203 && view.at(224) == 55174 && view.at(232) == 55180);
    const units::Car car = {2, 2, 1, 1, 1, true};
    for (int mode = 0; mode < units::modes; ++mode) {
        screen.units(units::resolve(units::Mode(mode), car));
        const Meter same = shown(screen, 1600);
        assert(!memcmp(view.ids, same.ids, sizeof view.ids));
    }
    view = shown(screen, 1601);
    assert(view.at(210) == 55169 && view.at(215) == 55169 && view.at(202) == 55022 && view.at(204) == 55064);
    screen.deliver(0, "{\"acceleration\":{\"lateral\":-19.614,\"longitudinal\":9.807}}", 100);
    view = shown(screen);
    assert(view.at(201) == 55021 && view.at(203) == 55060 && view.at(211) == 55199 && view.at(216) == 55204);
    assert(view.at(217) == 55187 && view.at(225) == 55186);
    screen.deliver(0, "{\"acceleration\":{\"lateral\":19.615,\"longitudinal\":-19.615}}", 100);
    view = shown(screen);
    assert(view.at(210) == 55169 && view.at(215) == 55169 && view.at(224) == 55174 && view.at(232) == 55180);
    screen.deliver(0, "{\"acceleration\":{\"lateral\":0.19,\"longitudinal\":0}}", 100);
    assert(shown(screen).at(211) == 55201 && shown(screen).at(216) == 55205);
    screen.deliver(0, "{\"acceleration\":{\"lateral\":null,\"longitudinal\":1}}", 100);
    assert(shown(screen).at(210) == 55169 && shown(screen).at(215) == 55159);
    screen.enter();
    view = shown(screen);
    assert(view.at(215) == 55169 && view.at(217) == 55187 && view.at(225) == 55186);
    assert(view.at(224) == 55174 && view.at(232) == 55180);
}

static void controls() {
    Force screen;
    screen.deliver(1, "{\"acceleratorPedal\":{\"position\":100,\"ecoPosition\":3}}", 100);
    screen.deliver(2, "{\"steeringWheel\":{\"angle\":-35.5,\"speed\":7,\"error\":0}}", 100);
    screen.deliver(3, "{\"brakeContact\":-2}", 100);
    Meter view = shown(screen, 1600);
    assert(view.at(233) == 55147 && view.at(234) == 55147 && view.at(235) == 55148 && view.at(205) == 55115);
    assert(view.at(236) == 55153 && view.at(237) == 55150 && view.at(238) == 55158);
    // the car counts degrees to the left
    assert(view.at(239) == 55208 && view.at(206) == 55134 && view.at(240) == 55211);
    view = shown(screen, 1601);
    assert(view.at(233) == 55157 && view.at(236) == 55157 && view.at(240) == 55209);
    assert(view.at(205) == 55085 && view.at(206) == 55131 && view.at(239) == 55206);
    screen.deliver(2, "{\"steeringWheel\":{\"angle\":999,\"error\":0}}", 100);
    assert(shown(screen).at(206) == 55116 && shown(screen).at(239) == 55207);
    screen.deliver(1, "{\"acceleratorPedal\":{\"position\":45}}", 100);
    screen.deliver(3, "{\"brakeContact\":0}", 100);
    assert(shown(screen).at(205) == 55099 && shown(screen).at(240) == 55210);
    const char* wheel[] = {"{\"steeringWheel\":{\"angle\":1,\"error\":1}}", "{\"steeringWheel\":{\"angle\":1}}",
                           "{\"steeringWheel\":{\"angle\":-1000,\"error\":0}}", 0};
    for (unsigned i = 0; i < 4; ++i) {
        screen.deliver(2, wheel[i], 100);
        assert(shown(screen).at(236) == 55157 && shown(screen).at(206) == 55131);
    }
    const char* bad[] = {"-1", "101", "1.5", "null"};
    for (unsigned i = 0; i < 4; ++i) {
        char text[80];
        snprintf(text, sizeof text, "{\"acceleratorPedal\":{\"position\":%s}}", bad[i]);
        screen.deliver(1, text, 100);
        assert(shown(screen).at(233) == 55157);
    }
    screen.deliver(3, "{\"brakeContact\":2147483648}", 100);
    assert(shown(screen).at(240) == 55209);
    screen.deliver(3, "{\"brakeContact\":0.5}", 100);
    assert(shown(screen).at(240) == 55209);
}

int main() {
    axes();
    controls();
}
