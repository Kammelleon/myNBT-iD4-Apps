// SPDX-License-Identifier: GPL-3.0-only
// configuration and clock-driven shift stages
#ifndef NBT_CLUSTER_SHIFT_H
#define NBT_CLUSTER_SHIFT_H

#include <stddef.h>
#include <stdint.h>

namespace shift {

enum Mode { Off, Listen, Light };
enum Picture { Blank, One, Two, Three, Cue };

struct Config {
    Mode mode;
    int start_rpm, step_rpm, cue_rpm, hysteresis_rpm;
    uint32_t stale_ms;
    Config();
};

typedef void (*BadSetting)(const char* key);
Config readConfig(const char* path, BadSetting bad);
int decodeRpm(const uint8_t* bytes, size_t length);
bool plausibleRpm(int rpm, int previous_rpm, uint32_t gap_ms);
bool gearAllowsLight(int gear);

struct Sample {
    int rpm, gear;
    uint32_t at_ms, gear_epoch, reset_epoch;
};

struct Stages {
    Picture steady;
    bool latched, pulsing, initialized;
    uint32_t cue_ms, gear_epoch, reset_epoch, gear_change_ms;
    bool settling;
    Stages();
};

Picture update(Stages& state, const Config& config, const Sample& sample, uint32_t now_ms);

} // namespace shift

#endif
