// SPDX-License-Identifier: GPL-3.0-only
// what the panel shows at idle, under load, in the cold and without values
#include "apps/my-dash/page/test_scene.hpp"
#include "apps/my-dash/page/test_pressure.hpp"

static void warmIdle() {
    sport_page::Dash page;
    useN55(page);
    answerAll(page, 2000);
    feedTank(page, 38, 394, 80, 212, 5000);
    burn(page, 361, 1);
    show(page, idleData(), 5050, "idle");
    assert(boostNumber(M_BOOST, WHITE70, LEAD70) == 0 && railNumber(M_RAIL, WHITE32, LEAD32) == 90);
    assert(railNumber(M_RAIL_TARGET, GRAY18, LEAD18) == 90 && number(M_LAMBDA, WHITE32, WHITE32_DOT) == 99);
    assert(at(M_LAMBDA_TARGET) == LAMBDA_TARGETS + 40);
    assert(number(M_OIL, WHITE44) == 81 && number(M_COOLANT, WHITE44) == 95 && number(M_GEARBOX, BLUE44) == 71);
    // 1.3 L/h
    assert(at(M_USE) == TENTHS + 11 && at(M_USE + 1) == TENTHS + 3 && at(M_USE_UNIT) == USE_UNIT + 4);
    assert(at(M_TANK) == TANK + 38 && at(M_TANK_BAR) == TANK_BAR + 19 && number(M_RANGE, WHITE44) == 394);
    assert(at(M_BATTERY) == PERCENT + 80 && at(M_CHARGE) == unsigned(CABINS + 32 - CABIN_LOW));
    assert(at(M_PRESSURE) == PRESSURE_TENTHS + 15);
    assert(at(M_VOLTS) == VOLTS + 150 - VOLTS_LOW && at(M_DRIVE) == DRIVE + 1 && at(M_FLAP) == FLAP + 2);
    assert(at(M_WATER_TARGET) == WATER_TARGET + 109 - WATER_LOW);
    assert(at(M_PRESSURE_MARK) == PRESSURE_TARGETS + 15);
}

static void fullLoad() {
    sport_page::Dash page;
    useN55(page);
    answerAll(page, 2000);
    SportData data = idleData();
    data.kmh = 120;
    data.coolant = 104;
    page.didReply(boost, boostRaw(690), 9000);
    page.didReply(target, unsigned((air_hpa + 720) / 0.0390625 + .5), 9000);
    page.didReply(rail, 39600, 9000);
    page.didReply(lambda, unsigned(.86 * 4096), 9000);
    page.didReply(oil, 1530, 9000);
    page.didReply(gearbox, 150, 9000);
    page.didReply(flap, 0, 9000);
    burn(page, 13900, 4000);
    feedTank(page, 6, 1045, 100, -65, 9000);
    show(page, data, 9000, "load");
    assert(boostNumber(M_BOOST, WHITE70, LEAD70) == 69 && boostNumber(M_BOOST_TARGET, GRAY22, LEAD22) == 72);
    assert(at(M_BOOST_BAR) == BOOST_BAR + 28 && at(M_BOOST_MARK) == unsigned(BOOST_MARK + 73));
    assert(railNumber(M_RAIL, WHITE32, LEAD32) == 198 && number(M_LAMBDA, WHITE32, WHITE32_DOT) == 86);
    assert(number(M_OIL, RED44) == 153 && number(M_GEARBOX, WHITE44) == 102 && at(M_FLAP) == FLAP + 1);
    assert(at(M_USE_UNIT) == USE_UNIT + 2 && number(M_RANGE, WHITE44) == 999);
    assert(at(M_CABIN) == unsigned(CABINS - 7 - CABIN_LOW) && at(M_TANK_BAR) == TANK_BAR + 3);
    // the peak stays for two seconds
    page.didReply(boost, boostRaw(200), 9500);
    show(page, data, 9500);
    assert(at(M_BOOST_BAR) == BOOST_BAR + 8 && at(M_PEAK) == PEAK + 28);
    show(page, data, 11450);
    assert(at(M_PEAK) == PEAK);
}

static void cold() {
    sport_page::Dash page;
    useN55(page);
    answerAll(page, 9000);
    SportData data = idleData();
    data.coolant = -12;
    page.didReply(boost, unsigned(400 / 0.078125), 9100);
    page.didReply(lambda, 65535, 9100);
    page.didReply(oil, 65536 - 120, 9100);
    page.didReply(gearbox, 38, 9100);
    show(page, data, 9100);
    // vacuum shows as zero, a fuel cut fills the lambda bar
    assert(boostNumber(M_BOOST, WHITE70, LEAD70) == 0 && at(M_LAMBDA_BAR) == SLIM_BAR + 24);
    assert(number(M_OIL, BLUE44) == -12 && number(M_COOLANT, BLUE44) == -12 && number(M_GEARBOX, BLUE44) == -10);
}

// a manual gearbox reports no temperature, so charge air and the cabin move up
static void manualGearbox() {
    sport_page::Dash page;
    useN55(page);
    page.useChoices(Choices(false, false, true));
    page.blank(ids);
    assert(at(M_BACKDROP) == BACKDROP_MANUAL && at(M_GEARBOX) == WHITE44 + 10 && at(M_GEARBOX_BAR) == AIR_BAR);
    answerAll(page, 2000);
    feedTank(page, 38, 394, 80, 212, 5000);
    burn(page, 361, 1);
    show(page, idleData(), 5050, "manual");
    assert(at(M_SPLIT) == SPLIT_MANUAL && number(M_GEARBOX, WHITE44) == 32 && at(M_GEARBOX_BAR) == AIR_BAR + 9);
    assert(at(M_CHARGE) == LINES && at(M_CABIN) == unsigned(CABINS + 21 - CABIN_LOW));
    page.didReply(charge, 151, 5100);  // 65 degrees
    show(page, idleData(), 5150, "hot");
    assert(number(M_GEARBOX, RED44) == AIR_HOT);
}

static void missing() {
    sport_page::Dash page;
    unsigned blank[sport_page::max_images];
    page.useChoices(Choices(true, true));
    page.blank(ids);
    memcpy(blank, ids, sizeof blank);
    useN55(page);
    answerAll(page, 1000);
    // a car without the oil sensor shows iDrive's oil temperature
    page.didReply(oil, 0, 1100);
    show(page, idleData(), 1200);
    assert(number(M_OIL, WHITE44) == 96);
    page.didReply(boost, 70000, 1300);  // too wide for two bytes
    show(page, idleData(), 1300);
    assert(at(M_BOOST) == WHITE70 + 10);
    show(page, SportData(), 400000);
    assert(!memcmp(ids, blank, page.count() * sizeof *ids));
}

static void everyRawNumber() {
    sport_page::Dash page;
    useN55(page);
    for (unsigned raw = 0; raw < 65536; raw += 7) {
        const uint64_t ms = 300000 + raw;
        for (unsigned i = 0; i < used; ++i) {
            const bool byte = i == charge || i == flap || i == drive;
            page.didReply(i, byte ? raw & 255 : raw, ms);
        }
        SportData data = idleData();
        data.coolant = data.oil = int(raw % 241) - 40;
        data.kmh = raw % 300;
        feedTank(page, raw % 100, raw % 3001, raw % 101, int(raw % 1200) - 500, ms);
        show(page, data, ms);
    }
}

int main() {
    warmIdle();
    fullLoad();
    cold();
    oilPressure();
    manualGearbox();
    missing();
    everyRawNumber();
    puts("My BMW panel passed");
}
