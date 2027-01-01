// SPDX-License-Identifier: GPL-3.0-only
// verify comparisons, reply age, refusals and the request schedule
#include "apps/modo-sovietico/health/health.h"
#include <assert.h>
#include <limits.h>
#include <stdio.h>

static void reply(HealthState *state, unsigned index, int32_t units, uint64_t stamp_ms)
{
    assert(health_value(state, index, units, stamp_ms));
}

static void examples(void)
{
    HealthState state = {.now_ms = 0};
    reply(&state, HEALTH_AMBIENT, 25600, 13);
    reply(&state, HEALTH_BOOST, 56320, 381);
    reply(&state, HEALTH_BOOST_TARGET, 57600, 702);
    HealthComparison boost = health_compare(&state, HEALTH_BOOST);
    assert(boost.actual == 120 && boost.target == 125 && boost.difference == -5 && boost.paired && !boost.saturated);
    reply(&state, HEALTH_RAIL, 36000, 1003);
    reply(&state, HEALTH_RAIL_TARGET, 38000, 1310);
    HealthComparison rail = health_compare(&state, HEALTH_RAIL);
    assert(rail.actual == 180 && rail.target == 190 && rail.difference == -10 && rail.paired);
    reply(&state, HEALTH_LAMBDA, 3441, 1661);
    reply(&state, HEALTH_LAMBDA_TARGET, 3400, 2059);
    HealthComparison lambda = health_compare(&state, HEALTH_LAMBDA);
    assert(lambda.actual == 84 && lambda.target == 83 && lambda.difference == 1 && lambda.paired);
    reply(&state, HEALTH_CHARGE, 573, 2973);
    assert(health_temperature(&state, HEALTH_CHARGE) == 143);
    reply(&state, HEALTH_CHARGE, -192, 2980);
    assert(health_temperature(&state, HEALTH_CHARGE) == -48);
}

static void schedule(void)
{
    HealthState state = {.now_ms = 0};
    unsigned i;
    assert(health_due(&state, 1) == 255);
    for (i = 0; i < HEALTH_OIL; ++i) reply(&state, i, 0, 100);
    assert(health_due(&state, 1749) == 60 && health_due(&state, 1750) == 63);
    assert(health_due(&state, 3100) == 127 && health_due(&state, 10100) == 255);
    assert(!health_value(&state, HEALTH_RAIL, 1, 99) && !health_value(&state, HEALTH_OIL, 90, 200));
}

static void refusal(void)
{
    HealthState state = {.now_ms = 0};
    reply(&state, HEALTH_AMBIENT, 25600, 11);
    assert(health_status(&state, HEALTH_AMBIENT) == HEALTH_FRESH);
    health_refuse(&state, HEALTH_AMBIENT);
    health_refuse(&state, HEALTH_OIL);
    assert(health_status(&state, HEALTH_AMBIENT) == HEALTH_REFUSED && health_due(&state, 10100) == 127);
    assert(!health_value(&state, HEALTH_AMBIENT, 25600, 91) && health_status(&state, HEALTH_OIL) == HEALTH_STALE);
    assert(health_compare(&state, HEALTH_BOOST).actual_status == HEALTH_REFUSED);
}

static void gaps(void)
{
    HealthState state = {.now_ms = 0};
    SportData cds = {.oil = -40, .coolant = 200, .valid = SPORT_OIL | SPORT_COOLANT};
    health_sample(&state, &cds, 60);
    reply(&state, HEALTH_BOOST, 56320, 72);
    reply(&state, HEALTH_BOOST_TARGET, 65535, 672);
    HealthComparison boost = health_compare(&state, HEALTH_BOOST);
    assert(boost.actual_status == HEALTH_STALE && boost.paired && boost.saturated && boost.difference == -36);
    assert(boost.outside_tolerance);
    reply(&state, HEALTH_BOOST_TARGET, 65535, 673);
    assert(!health_compare(&state, HEALTH_BOOST).paired);
    health_sample(&state, 0, 3060);
    assert(health_status(&state, HEALTH_OIL) == HEALTH_FRESH);
    health_sample(&state, 0, 3061);
    assert(health_status(&state, HEALTH_OIL) == HEALTH_STALE);
    cds.oil = INT_MAX;
    cds.valid = SPORT_OIL;
    health_sample(&state, &cds, 3901);
    assert(health_status(&state, HEALTH_OIL) == HEALTH_STALE && health_status(&state, HEALTH_COOLANT) == HEALTH_STALE);
    reply(&state, HEALTH_BOOST, 131070, 3905);
    reply(&state, HEALTH_BOOST_TARGET, 65535, 4051);
    reply(&state, HEALTH_AMBIENT, 25600, 4213);
    boost = health_compare(&state, HEALTH_BOOST);
    assert(boost.actual == 412 && boost.target == 156 && boost.difference == 256);
    health_sample(&state, 0, 8905);
    assert(health_compare(&state, HEALTH_BOOST).paired);
    health_sample(&state, 0, 8906);
    assert(!health_compare(&state, HEALTH_BOOST).paired);
    assert(health_status(&state, HEALTH_BOOST_TARGET) == HEALTH_FRESH);
}

// zeros keep the schedule but never pass for a healthy engine
static void zeros(void)
{
    HealthState state = {.now_ms = 0};
    unsigned i;
    for (i = 0; i < HEALTH_CHARGE; ++i) reply(&state, i, 0, 100 + 30 * i);
    reply(&state, HEALTH_AMBIENT, 0, 400);
    for (i = HEALTH_BOOST; i <= HEALTH_LAMBDA; i += 2) {
        const HealthComparison c = health_compare(&state, (enum HealthChannel)i);
        assert(c.paired == (i == HEALTH_RAIL) && !c.outside_tolerance);
    }
    assert(health_status(&state, HEALTH_AMBIENT) == HEALTH_STALE && health_due(&state, 401) == 124);
    reply(&state, HEALTH_AMBIENT, 65535, 402);
    assert(health_status(&state, HEALTH_AMBIENT) == HEALTH_STALE);
    reply(&state, HEALTH_AMBIENT, 25600, 403);
    assert(health_status(&state, HEALTH_AMBIENT) == HEALTH_FRESH);
}

int main(void)
{
    examples();
    schedule();
    refusal();
    gaps();
    zeros();
    puts("Modo Sovietico comparisons: schedule, refusal, CDS routing and age checks passed");
    return 0;
}
