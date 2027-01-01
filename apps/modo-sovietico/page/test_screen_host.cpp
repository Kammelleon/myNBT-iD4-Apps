// SPDX-License-Identifier: GPL-3.0-only
// replies and CDS values through the page: what it asks for, shows and logs
#include "apps/modo-sovietico/page/screen.hpp"
#include <assert.h>

const sport_page::Files sport_page::files = SPORT_PAGE_FILES(".", "lib.so", "want", "did", "loaded", "sovietico.log",
                                                              "reader.log", "TEST");
using namespace sport_page;
enum { oil_bit = 1u << Telemetry::oil_channel, pressure_bit = 1u << Telemetry::pressure_channel };

// a late N55; the last line is the oil pressure
static const char* const n55 = "12 4205 2 0.078125 1 0 0\n12 4AB0 2 0.0390625 1 0 0\n12 58EF 2 0.0005 1 0 0\n"
    "12 4AC4 2 0.0005 1 0 0\n12 5889 2 0.00024414 1 0 0\n12 5816 2 0.00024414 1 0 0\n12 580F 1 0.75 1 -48 0\n"
    "12 4201 2 0.0390625 1 0 0\n12 4425 2 0.1 1 0 1\n12 586F 2 1 1 0 1\n";

struct Shown : Telemetry {
    unsigned ids[max_images];
    void use(const char* text) {
        sport::ChannelScale scales[channels];
        assert(sport::parseChannels(text, scales, channels));
        useChannels(scales);
    }
    void draw(uint64_t ms, int rpm, unsigned valid = SPORT_ALL) {
        const SportData data = {rpm, 118, 480, 96, 108, valid};
        expire(ms);
        select(data, ids);
    }
    void answer(const unsigned* raws, uint64_t ms) {
        for (unsigned i = 0; i < channels; ++i) didReply(i, raws[i], ms);
    }
    int temperature(HealthChannel channel) const {
        return health_status(&state(), channel) == HEALTH_FRESH ? health_temperature(&state(), channel) : -99;
    }
};

static const unsigned raws[] = {28288, 57600, 36200, 38000, 3441, 3400, 120, 25600, 931, 2816};

static bool logged(const char* text) {
    char buffer[8192] = {};
    const int fd = open(files.page_log, O_RDONLY);
    assert(fd >= 0 && read(fd, buffer, sizeof buffer - 1) > 0);
    close(fd);
    return strstr(buffer, text) != 0;
}

// without an install's table nothing is asked, and the performance values show all the same
static void unset() {
    Shown p;
    unsigned empty[max_images];
    p.blank(empty);
    p.enter();
    p.draw(1000, 700, 0);
    assert(!memcmp(p.ids, empty, p.count() * sizeof *empty) && !p.wantedDids(1000) && !p.feed(0));
    p.draw(1150, 700);
    assert(p.temperature(HEALTH_OIL) == 108 && p.temperature(HEALTH_COOLANT) == 96);
    assert(p.readings() == SPORT_ALL && sport::channelCount == Telemetry::channels);
}

static void comparisons() {
    Shown p;
    p.use(n55);
    assert(p.wantedDids(1000) == 1023);
    p.answer(raws, 1000);
    p.draw(1000, 700);
    const HealthComparison boost = health_compare(&p.state(), HEALTH_BOOST);
    const HealthComparison rail = health_compare(&p.state(), HEALTH_RAIL);
    assert(boost.actual == 121 && boost.target == 125 && boost.difference == -4);
    assert(rail.actual == 181 && rail.target == 190 && rail.difference == -9);
    assert(p.temperature(HEALTH_CHARGE) == 42 && p.temperature(HEALTH_OIL) == 93);
    assert(p.temperature(HEALTH_COOLANT) == 96);
    // rail, lambda and the oil pressure stay in every round
    assert(p.wantedDids(1001) == (60u | pressure_bit) && p.wantedDids(2650) == (63u | pressure_bit));
    p.didRefused(HEALTH_LAMBDA);
    p.didRefused(Telemetry::pressure_channel);
    assert(p.wantedDids(1001) == 44 && logged("DID 5889 refused") && logged("DID 586F refused"));
    p.didReply(HEALTH_RAIL, 36400, 12000);
    assert(logged("DID 58EF ms=12000 raw=36400 raw_min=36200 raw_max=36400"));
    p.didReply(HEALTH_CHARGE, 256, 12001);
    p.didReply(HEALTH_RAIL, 65536, 12001);
    assert(!p.state().values[HEALTH_CHARGE].valid && !p.state().values[HEALTH_RAIL].valid);
    p.didReply(Telemetry::channels, 1, 12002);
    p.didRefused(Telemetry::channels);
}

// the lowest value waits for five seconds of a running engine and the proof that it runs on
static void pressure() {
    Shown p;
    p.use(n55);
    for (uint64_t ms = 1000; ms <= 12100; ms += 300) {
        p.answer(raws, ms);
        p.draw(ms, 700);
        assert(p.pressure().now.number == 182 && p.pressure().lowest.valid == (ms >= 9100));
    }
    assert(p.pressure().lowest.number == 182 && p.pressure().highest.number == 182);
    p.draw(14601, 700);
    assert(!p.pressure().now.valid && p.pressure().highest.valid);
    p.use(n55);
    assert(!p.pressure().highest.valid && p.wantedDids(14700) == 1023);
}

// the engine's sensor comes first, then iDrive's value, and a value that iDrive lost is not kept
static void oilTemperature() {
    Shown p;
    p.use(n55);
    p.draw(1000, 700);
    assert(p.temperature(HEALTH_OIL) == -99 && p.temperature(HEALTH_COOLANT) == 96);
    p.didReply(Telemetry::oil_channel, 931, 1500);
    p.draw(1500, 700);
    assert(p.temperature(HEALTH_OIL) == 93 && !(p.wantedDids(1500) & oil_bit));
    p.didRefused(Telemetry::oil_channel);
    p.draw(1650, 700);
    assert(p.temperature(HEALTH_OIL) == 108 && !(p.wantedDids(20000) & oil_bit));
    p.draw(1800, 700, SPORT_RPM);
    assert(p.temperature(HEALTH_OIL) == -99 && p.temperature(HEALTH_COOLANT) == -99);
    // a sensor that stays silent while the others answer is given up
    p.use(n55);
    p.didReply(HEALTH_RAIL, 36200, 30000);
    p.didReply(Telemetry::pressure_channel, 2816, 40000);
    assert(!(p.wantedDids(40000) & oil_bit));
}

// a table that lacks a value shows it as not available and never asks for it
static void partial() {
    Shown p;
    p.use("12 4205 2 0.078125 1 0 0\n-\n-\n-\n-\n-\n-\n12 4201 2 0.0390625 1 0 0\n-\n12 586F 2 1 1 0 1\n");
    assert(p.wantedDids(1000) == (129u | pressure_bit));
    assert(health_status(&p.state(), HEALTH_RAIL) == HEALTH_REFUSED);
    p.draw(1000, 700);
    assert(p.temperature(HEALTH_OIL) == 108);
}

int main() {
    unlink(files.page_log);
    unset();
    comparisons();
    pressure();
    oilTemperature();
    partial();
    puts("Modo Sovietico page verified");
}
