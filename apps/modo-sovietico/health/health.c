// SPDX-License-Identifier: GPL-3.0-only
// keep the decoded replies of this visit and select the channels that are due
#include "apps/modo-sovietico/health/health.h"

enum { SLOT_MS = 250, SLOTS = 40, CDS_PERIOD_MS = 1000 };

static const unsigned per_cycle[HEALTH_OIL] = {6, 4, 8, 6, 8, 4, 3, 1};

static void advance(HealthState *state, uint64_t stamp_ms)
{
    if (stamp_ms > state->now_ms)
        state->now_ms = stamp_ms;
}

// an absolute pressure under 20 kPa, an ambient pressure over 120 kPa or a lambda under 0.5 is a bad reply
static int plausible(unsigned index, int32_t units)
{
    enum { min_pressure = 20 * 256, max_ambient = 120 * 256, min_lambda = 4096 / 2 };
    if (index == HEALTH_AMBIENT)
        return units >= min_pressure && units <= max_ambient;
    if (index == HEALTH_BOOST || index == HEALTH_BOOST_TARGET)
        return units >= min_pressure;
    if (index == HEALTH_LAMBDA || index == HEALTH_LAMBDA_TARGET)
        return units >= min_lambda;
    return 1;
}

int health_value(HealthState *state, unsigned index, int32_t units, uint64_t stamp_ms)
{
    HealthValue *value = index < HEALTH_OIL ? &state->values[index] : 0;
    if (!value || stamp_ms < value->stamp_ms || value->refused)
        return 0;
    advance(state, stamp_ms);
    *value = (HealthValue){stamp_ms, units, 1, 0, !plausible(index, units), 0};
    return 1;
}

static void sample_temperature(HealthValue *value, int degrees_c, int valid, uint64_t stamp_ms)
{
    if (stamp_ms < value->stamp_ms)
        return;
    if (!valid || degrees_c < -40 || degrees_c > 200)
        *value = (HealthValue){stamp_ms, 0, 0, 0, 0, 0};
    else
        *value = (HealthValue){stamp_ms, degrees_c, 1, 0, 0, 0};
}

void health_sample(HealthState *state, const SportData *sample, uint64_t stamp_ms)
{
    advance(state, stamp_ms);
    if (!sample)
        return;
    sample_temperature(&state->values[HEALTH_OIL], sample->oil, sample->valid & SPORT_OIL, stamp_ms);
    sample_temperature(&state->values[HEALTH_COOLANT], sample->coolant, sample->valid & SPORT_COOLANT, stamp_ms);
}

void health_refuse(HealthState *state, unsigned index)
{
    if (index < HEALTH_OIL)
        state->values[index].refused = 1;
}

unsigned health_due(const HealthState *state, uint64_t now_ms)
{
    const unsigned boost_ms = 1650, charge_ms = 3000, ambient_ms = 10000;
    const unsigned period_ms[HEALTH_OIL] = {boost_ms, boost_ms, 0, 0, 0, 0, charge_ms, ambient_ms};
    unsigned i, mask = 0;
    for (i = 0; i < HEALTH_OIL; ++i) {
        const HealthValue *value = &state->values[i];
        if (!value->refused && (!value->valid || (now_ms >= value->stamp_ms &&
            now_ms - value->stamp_ms >= period_ms[i])))
            mask |= 1u << i;
    }
    return mask;
}

enum HealthStatus health_status(const HealthState *state, enum HealthChannel channel)
{
    const HealthValue *value = &state->values[channel];
    unsigned max_age_ms = channel < HEALTH_OIL ? 3 * SLOT_MS * SLOTS / per_cycle[channel] : 3 * CDS_PERIOD_MS;
    if (value->refused)
        return HEALTH_REFUSED;
    if (!value->valid || value->implausible || state->now_ms - value->stamp_ms > max_age_ms)
        return HEALTH_STALE;
    return HEALTH_FRESH;
}
