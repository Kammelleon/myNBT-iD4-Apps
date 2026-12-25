// SPDX-License-Identifier: GPL-3.0-only
// verify Health with an install's channels file in place of the built-in table
#include "apps/tuning-health/page/screen.hpp"
#include <assert.h>

const sport_page::Files sport_page::files = SPORT_PAGE_FILES(".", "health.so", "want", "did", "loaded",
    "health.log", "reader.log", "HEALTH");

using namespace sport_page;
static unsigned ids[max_images];
static unsigned model(unsigned n) { return ids[n-31]; }

// the MEVD17.2 profile written as a channels file must show exactly what the built-in table shows
static void profile() {
    sport::ChannelScale scales[Health::channels];
    assert(sport::parseChannels("12 4205 2 0.078125 1 0 0\n12 4AB0 2 0.0390625 1 0 0\n12 58EF 2 0.0005 1 0 0\n"
                                "12 4AC4 2 0.0005 1 0 0\n12 5889 2 0.00024414 1 0 0\n12 5816 2 0.00024414 1 0 0\n"
                                "12 580F 1 0.75 1 -48 0\n12 4201 2 0.0390625 1 0 0\n-\n", scales, Health::channels));
    Health built, loaded;
    built.enter();
    loaded.enter();
    loaded.useChannels(scales);
    const unsigned raws[][HEALTH_OIL] = {
        {28288, 57600, 36200, 38000, 3441, 3400, 120, 25600}, {12800, 65535, 0, 65535, 4096, 4095, 255, 25000},
        {0, 1, 1, 0, 65535, 0, 0, 1}};
    unsigned a[max_images], b[max_images];
    for (unsigned r = 0; r < 3; ++r) {
        for (unsigned i = 0; i < HEALTH_OIL; ++i) {
            built.didReply(i, raws[r][i], 1000 + r);
            loaded.didReply(i, raws[r][i], 1000 + r);
        }
        built.expire(1000 + r);
        loaded.expire(1000 + r);
        built.select(SportData(), a);
        loaded.select(SportData(), b);
        assert(!memcmp(a, b, built.count() * sizeof(unsigned)));
    }
    scales[HEALTH_RAIL] = sport::ChannelScale();
    scales[HEALTH_RAIL_TARGET] = sport::ChannelScale();
    Health partial;
    partial.enter();
    partial.useChannels(scales);
    assert(partial.wantedDids(1) == 255u - 12u);
    partial.expire(1);
    partial.select(SportData(), ids);
    assert(model(46) == 55016 && model(47) == 55015 && model(49) == 55042);
}

// an intake sensor's raw zero on a profile with the Kelvin offset is no reading, not 273 degrees
static void wildCharge() {
    sport::ChannelScale scales[Health::channels];
    assert(sport::parseChannels("12 4205 2 0.078125 1 0 0\n12 4AB0 2 0.0390625 1 0 0\n12 58EF 2 0.0005 1 0 0\n"
                                "12 4AC4 2 0.0005 1 0 0\n12 5889 2 0.00024414 1 0 0\n12 5816 2 0.00024414 1 0 0\n"
                                "12 4843 2 0.1 1 -273.14 0\n12 4201 2 0.0390625 1 0 0\n-\n", scales, Health::channels));
    Health health;
    health.enter();
    health.useChannels(scales);
    health.didReply(HEALTH_CHARGE, 0, 1000);
    assert(!health.state().values[HEALTH_CHARGE].valid);
    health.didReply(HEALTH_CHARGE, 65535, 1001);
    assert(!health.state().values[HEALTH_CHARGE].valid);
    health.didReply(HEALTH_CHARGE, 3131, 1002);
    assert(health.state().values[HEALTH_CHARGE].valid && health.state().values[HEALTH_CHARGE].units == 160);
}

// the lines of D75BX7A0: a rail channel that reaches 3000 bar turns the page into a diesel's
static void diesel() {
    sport::ChannelScale scales[Health::channels];
    assert(sport::parseChannels("12 4841 2 0.15259 1 0 0 list\n12 42C8 2 0.091554 1 0 0 list\n"
                                "12 4748 2 0.0045777 1 0 0 list\n12 4715 2 0.0045777 1 0 0 list\n"
                                "12 4AF4 2 0.001 1 0 0 list\n-\n12 4843 2 0.01 1 -100 0 list\n"
                                "12 4CF0 2 0.030518 1 0 0 list\n-\n", scales, Health::channels));
    Health health;
    health.enter();
    assert(!health.state().diesel);
    health.useChannels(scales);
    assert(health.state().diesel && health.wantedDids(1) == 255u - 32u);
    const unsigned raws[HEALTH_OIL] = {14483, 24576, 25777, 27306, 1850, 0, 14200, 32768};
    for (unsigned i = 0; i < HEALTH_OIL; ++i)
        if (i != HEALTH_LAMBDA_TARGET) health.didReply(i, raws[i], 1000);
    health.expire(1000);
    const HealthComparison boost = health_compare(&health.state(), HEALTH_BOOST);
    const HealthComparison rail = health_compare(&health.state(), HEALTH_RAIL);
    const HealthComparison lambda = health_compare(&health.state(), HEALTH_LAMBDA);
    assert(boost.actual == 121 && boost.target == 125 && !boost.outside_tolerance && !boost.saturated);
    assert(rail.actual == 1180 && rail.target == 1250 && rail.difference == -70 && !rail.outside_tolerance);
    assert(lambda.actual == 185 && lambda.no_target && !boost.no_target);
    assert(health_temperature(&health.state(), HEALTH_CHARGE) == 42);
    health.blank(ids);
    assert(model(31) == 55604);
    // the highest pressure scale of a petrol engine
    scales[HEALTH_RAIL].mul = 0.002;
    health.useChannels(scales);
    assert(!health.state().diesel);
}

int main() {
    profile();
    wildCharge();
    diesel();
    puts("Health channels file checks passed");
}
