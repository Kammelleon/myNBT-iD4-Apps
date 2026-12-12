// SPDX-License-Identifier: GPL-3.0-only
// decode engine speed and select the current shift picture
#include "runtime/cluster/shift/shift.h"

namespace shift {

int decodeRpm(const uint8_t* bytes, size_t length)
{
    if (!bytes || length != 2) return -1;
    const unsigned word = (bytes[0] << 8) | bytes[1];
    return word == 0xffff ? -1 : static_cast<int>(word / 4);
}

bool plausibleRpm(int rpm, int previous_rpm, uint32_t gap_ms)
{
    if (rpm < 0 || rpm > 8000) return false;
    if (previous_rpm < 0 || gap_ms > 2000) return true;
    const int allowance_rpm = 600 + 16 * static_cast<int>(gap_ms);
    const int difference_rpm = rpm - previous_rpm;
    return difference_rpm <= allowance_rpm && difference_rpm >= -allowance_rpm;
}

bool gearAllowsLight(int gear)
{
    return gear > 0 && gear < 15 && gear != 2;
}

Stages::Stages() : steady(Blank), latched(false), pulsing(false), initialized(false),
                   cue_ms(0), gear_epoch(0), reset_epoch(0), gear_change_ms(0), settling(false) {}

Picture update(Stages& state, const Config& config, const Sample& sample, uint32_t now_ms)
{
    if (state.reset_epoch != sample.reset_epoch) {
        state.steady = Blank;
        state.pulsing = false;
        state.reset_epoch = sample.reset_epoch;
    }
    if (!state.initialized || state.gear_epoch != sample.gear_epoch) {
        state.settling = state.initialized;
        state.gear_change_ms = now_ms;
        state.gear_epoch = sample.gear_epoch;
        state.initialized = true;
        state.latched = false;
        state.pulsing = false;
        state.steady = Blank;
    }
    if (sample.rpm < 0 || !gearAllowsLight(sample.gear) ||
        now_ms - sample.at_ms > config.stale_ms ||
        (state.settling && now_ms - state.gear_change_ms < 350)) {
        state.steady = Blank;
        state.pulsing = false;
        return Blank;
    }
    state.settling = false;
    for (int level = Three; level >= One; --level) {
        const int threshold_rpm = config.start_rpm + (level - One) * config.step_rpm;
        const int fall_rpm = state.steady >= level ? config.hysteresis_rpm : 0;
        if (sample.rpm >= threshold_rpm - fall_rpm) {
            state.steady = static_cast<Picture>(level);
            break;
        }
        if (level == One) state.steady = Blank;
    }
    if (sample.rpm < config.start_rpm + 2 * config.step_rpm) state.latched = false;
    if (sample.rpm < config.cue_rpm - config.hysteresis_rpm || now_ms - state.cue_ms >= 250)
        state.pulsing = false;
    if (sample.rpm >= config.cue_rpm && !state.latched) {
        state.latched = state.pulsing = true;
        state.cue_ms = now_ms;
    }
    return state.pulsing ? Cue : state.steady;
}

} // namespace shift
