// SPDX-License-Identifier: GPL-3.0-only
// verify Health selections from parsed reader records and temperature callbacks
#include "apps/tuning-health/page/screen.hpp"
#include <assert.h>

const sport_page::Files sport_page::files = SPORT_PAGE_FILES(".", "health.so", "want", "did", "loaded",
    "health.log", "reader.log", "HEALTH");

using namespace sport_page;
#include "apps/tuning-health/page/test_saturated.hpp"
static unsigned ids[max_images];
static unsigned model(unsigned n) { return ids[n-31]; }

static void show(Health& screen, unsigned ms) {
    screen.expire(ms);
    screen.select(SportData(), ids);
}

static void visit(Health& screen) {
    unsigned empty[max_images];
    screen.blank(empty);
    screen.enter();
    show(screen, 1);
    assert(screen.count() == 57 && screen.wantedDids(1) == 255);
    assert(!memcmp(ids, empty, screen.count()*sizeof(unsigned)));
    assert(model(32) == 55004 && model(33) == 55006 && model(51) == 55054 && model(55) == 55110);
    assert(model(64) == 55263 && model(75) == 55650 && model(87) == 55092);
    DidVisit visit = DidVisit();
    DidRecord record;
    visit.wanted = 255;
    assert(record.parse("S3 0 100 28288 100 57600 100 36200 100 38000 100 3441 100 3400 100 120 100 25600\n"));
    visit.collect(screen, record, 255, 100, 1);
    screen.deliver(0, "{\"temperature\":{\"oil\":108,\"engine\":96}}", 100);
    show(screen, 100);
    assert(model(54) == 55101 && model(55) == 55102 && model(56) == 55114);
    assert(model(63) == 55234 && model(64) == 55300 && model(69) == 55253 && model(70) == 55279);
    assert(model(36) == 55034 && model(44) == 55049 && model(46) == 55019);
    assert(model(51) == 55078 && model(52) == 55089 && model(53) == 55065);
    assert(model(78) == 55620 && model(82) == 55623 && model(86) == 55622);
    screen.didReply(0, 24960, 200);
    show(screen, 200);
    assert(model(56) == 55713 && model(69) == 55453 && model(70) == 55505);
    assert(record.parse("S3 48 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0\n"));
    visit.collect(screen, record, 255, 210, 1);
    show(screen, 210);
    assert(model(61) == 55112 && model(68) == 55264 && model(53) == 55054);
    assert(model(74) == 55264 && !(screen.wantedDids(9000) & 48));
    show(screen, 3101);
    assert(model(79) == 55650 && model(83) == 55650 && model(82) == 55600 && model(86) == 55600);
}

static void limits(Health& screen) {
    const unsigned ages[] = {5000, 7500, 3750, 5000, 3750, 7500, 10000, 30000};
    for (unsigned i = 0; i < HEALTH_OIL; ++i) {
        HealthState state = HealthState();
        // the highest reply, except ambient pressure, whose highest real reading is about 1000 hPa
        const bool ambient = i == HEALTH_AMBIENT;
        const unsigned char bytes[] = {static_cast<unsigned char>(ambient ? 100 : 255),
                                       static_cast<unsigned char>(ambient ? 0 : 255)};
        const HealthChannel channel = HealthChannel(i);
        assert(health_reply(&state, health_did(i), bytes, i == 6 ? 1 : 2, 100));
        state.now_ms = ages[i]+100;
        assert(health_status(&state, channel) == HEALTH_FRESH);
        ++state.now_ms;
        assert(health_status(&state, channel) == HEALTH_STALE);
        screen.enter();
        screen.didReply(i, i == 6 ? 256 : 65536, 100);
        assert(screen.wantedDids(101) == 255);
    }
    screen.deliver(0, "{\"temperature\":{\"engine\":-40,\"oil\":200}}", 100);
    show(screen, 3100);
    assert(model(82) == 55637 && model(81) == 55657 && model(85) == 55650 && model(84) == 55644);
    screen.deliver(0, "{\"temperature\":{\"oil\":201,\"engine\":-41}}", 3200);
    show(screen, 3200);
    assert(model(79) == 55650 && model(83) == 55650);
}

static void thresholds() {
    Models m;
    const int target[] = {50000, 30000, 4096};
    const int boundary[] = {1920, 3000, 204};
    const int outside[] = {1921, 3080, 205};
    Health screen;
    screen.didReply(HEALTH_AMBIENT, 25600, 100);
    for (unsigned i = 0; i < 3; ++i) {
        screen.didReply(2*i+1, target[i], 100);
        screen.didReply(2*i, i ? target[i] : target[i]/2, 100);
    }
    for (unsigned i = 0; i < 3; ++i) {
        const int center = i ? target[i] : target[i]/2;
        for (int sign = -1; sign <= 1; sign += 2) {
            screen.didReply(2*i, center + sign*boundary[i], 100);
            show(screen, 100);
            assert(model(54+3*i) < 55700 && model(70+2*i) < 55400);
            screen.didReply(2*i, center + sign*outside[i], 100);
            show(screen, 100);
            assert(model(54+3*i) >= 55700 && model(70+2*i) >= 55400);
        }
        screen.didReply(2*i, center, 100);
    }
    m.actual(54, 55100, Models::Reading(-256, true), HEALTH_FRESH);
    assert(m.at(56) == 55125 && m.at(55) == 55148 && m.at(54) == 55149);
    m.pair(69, 55200, Models::Reading(1600, true), HEALTH_FRESH, true);
    assert(m.at(69) == 55211 && m.at(70) == 55291);
}

static void bars() {
    const int degrees[][5] = {{0, 20, 40, 50, 60}, {40, 65, 90, 120, 150}, {40, 65, 90, 104, 117}};
    const HealthChannel channels[] = {HEALTH_CHARGE, HEALTH_OIL, HEALTH_COOLANT};
    HealthState state = HealthState();
    Models m;
    for (unsigned i = 0; i < 3; ++i) {
        HealthValue& v = state.values[channels[i]];
        v.valid = 1;
        for (unsigned j = 0; j < 5; ++j) {
            v.units = degrees[i][j] * (i ? 1 : 4);
            m.select(state, units::metric_units());
            assert(m.at(78+4*i) == 55600 + (j == 4 ? 37 : 9*j));
        }
    }
}

int main() {
    saturated();
    bars();
    thresholds();
    Health screen;
    visit(screen);
    screen.didReply(0, 30000, 10100);
    FILE* log = fopen(files.page_log, "r");
    assert(log);
    char line[160];
    bool range = false;
    while (fgets(line, sizeof line, log)) {
        if (strstr(line, "raw_min=24960 raw_max=30000")) range = true;
    }
    assert(!fclose(log) && range);
    limits(screen);
    visit(screen);
    puts("Health models, reader, visit and expiry checks passed");
}
