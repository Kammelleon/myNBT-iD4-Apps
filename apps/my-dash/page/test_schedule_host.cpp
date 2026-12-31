// SPDX-License-Identifier: GPL-3.0-only
// which values are asked for and when the reported drive counts
#include "apps/my-dash/page/test_scene.hpp"

static const unsigned fast = 1u << boost | 1u << lambda;

static void nothingWithoutChannels() {
    sport_page::Dash page;
    assert(!page.wantedDids(1000));
    useN55(page);
    assert(page.wantedDids(1000) == (1u << used) - 1);
    page.didRefused(oil);
    assert(!(page.wantedDids(1000) & (1u << oil)));
}

// boost and lambda in every round, the others at least 0.7 s apart
static void rounds() {
    sport_page::Dash page;
    useN55(page);
    page.expire(1000);
    answerAll(page, 1000);
    uint64_t last = 1000 + used;
    unsigned slow = 0;
    for (uint64_t ms = 10000; ms < 100000; ms += 150) {
        const unsigned wanted = page.wantedDids(ms), others = wanted & ~fast;
        assert((wanted & fast) == fast);
        if (!others) continue;
        for (unsigned i = 0; i < used; ++i) {
            if (!(others & (1u << i))) continue;
            page.didReply(i, idle_raw[i], ms);
            ++slow;
        }
        assert(ms - last >= apart_ms);
        last = ms;
    }
    assert(slow > 80 && slow < 128);
}

// 2WD and Sport count from four seconds after the start on, and the mode is asked again then
static void driveAfterStart() {
    sport_page::Dash page;
    useN55(page);
    answerAll(page, 9000);
    page.didReply(drive, 1, 9100);
    SportData data = idleData();
    data.rpm = 0;
    show(page, data, 9200);
    assert(at(M_DRIVE) == DRIVE);
    data.rpm = 700;
    show(page, data, 10000);
    assert(at(M_DRIVE) == DRIVE);
    // these would be due first
    page.didReply(target, idle_raw[target], 13000);
    page.didReply(pressure, idle_raw[pressure], 13000);
    page.didReply(pressure_target, idle_raw[pressure_target], 13000);
    assert(!(page.wantedDids(13900) & (1u << drive)) && page.wantedDids(14000) & (1u << drive));
    for (unsigned mode = 1; mode < 3; ++mode) {
        page.didReply(drive, mode, 14100 + mode);
        show(page, data, 14200);
        assert(at(M_DRIVE) == DRIVE + 1 + mode);
    }
    page.didReply(drive, 255, 14300);
    page.didReply(flap, 7, 14300);
    show(page, data, 14400);
    assert(at(M_DRIVE) == DRIVE && at(M_FLAP) == FLAP);
}

static void diesel() {
    sport_page::Dash page;
    useN55(page);
    page.useChoices(Choices(false, false, false, true));
    page.didReply(rail, 0xFFFF, 1000);
    page.didReply(pressure, 13, 1000);
    show(page, idleData(), 1100);
    assert(at(M_BACKDROP) == DIESEL && at(M_FLAP) == NO_FLAP && at(M_DRIVE) == NO_DRIVE);
    assert(at(M_WATER_TARGET) == NO_WATER_TARGET && at(M_LAMBDA_TARGET) == LAMBDA_TARGETS + 92);
    assert(at(M_PRESSURE_MARK) == PRESSURE_TARGETS + PRESSURE_FULL + 2);
    // 0.0005 MPa a unit in the N55's line: 327.7 bar
    assert(railNumber(M_RAIL, WHITE32, LEAD32) == 328);
}

// imperial units change the numbers and their captions, not the bars
static void imperial() {
    sport_page::Dash page;
    useN55(page);
    page.units(units::resolve(units::imperial, units::Car()));
    answerAll(page, 2000);
    feedTank(page, 38, 394, 80, 212, 5000);
    show(page, idleData(), 5050);
    assert(number(M_COOLANT, WHITE44) == 203 && number(M_RANGE, WHITE44) == 245 && at(M_TANK) == TANK_GAL + 10);
    assert(at(M_UNITS) == UNITS + 14 && at(M_UNITS_SPLIT) == UNITS_SPLIT + 14);
    assert(at(M_CABIN) == unsigned(CABINS_F + 70 - F_LOW) && at(M_OIL_BAR) == OIL_BAR + 9);
}

// the lambda reading of a standing engine is that of a fuel cut
static void standingEngine() {
    sport_page::Dash page;
    useN55(page);
    SportData data = idleData();
    page.didReply(lambda, 65535, 1000);
    show(page, data, 1100);
    assert(at(M_LAMBDA_BAR) == SLIM_BAR + 24);
    data.rpm = 0;
    show(page, data, 1200);
    assert(at(M_LAMBDA_BAR) == SLIM_BAR);
}

int main() {
    standingEngine();
    imperial();
    diesel();
    nothingWithoutChannels();
    rounds();
    driveAfterStart();
    puts("My BMW schedule passed");
}
