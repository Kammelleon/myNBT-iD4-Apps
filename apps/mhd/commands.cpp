// SPDX-License-Identifier: GPL-3.0-only
// the requests MHD's own code in the engine unit answers, for the page and nbt_mhd
#include "apps/mhd/ram_files.h"
#include "platform/engine-control/engine-control.hpp"

namespace {
using engine_control::Command;
// a map change is for a standing car; the cooling fan needs the engine
const Command commands[] = {
    {"map-1", 0, 3, 3, {0x2F, 0x01, 0x00}, true, 0, 0},
    {"map-2", 0, 3, 3, {0x2F, 0x01, 0x01}, true, 0, 0},
    {"map-3", 0, 3, 3, {0x2F, 0x01, 0x02}, true, 0, 0},
    {"map-4", 0, 3, 3, {0x2F, 0x01, 0x03}, true, 0, 0},
    {"flap-automatic", 0, 3, 3, {0x2F, 0x02, 0x00}, false, 0, 0},
    {"flap-open", 0, 3, 3, {0x2F, 0x02, 0x01}, false, 0, 0},
    {"flap-closed", 0, 3, 3, {0x2F, 0x02, 0x02}, false, 0, 0},
    {"cooling-normal", 0, 3, 3, {0x2F, 0x03, 0x00}, false, 0, 0},
    {"cooling-maximum", 0, 3, 3, {0x2F, 0x03, 0x01}, false, 500, 0},
};
// The two bytes that MHD's own app reads for its map switch: the highest map and the active one, both from 0. Recorded
// on an N55 with four maps; without a MultiMap both are 0. Other software may keep them elsewhere.
const engine_control::Active active_map = {0x0F1910, 0x801FFA40, "MHD2", 0x8FE8004B, 0x8FE80045, 0, 4};
// N55 with either wastegate, S55
const unsigned engines[] = {0x0F13F0, 0x0F1910, 0x0F1EA0};
}

const engine_control::App engine_control::app = {
    "NBTPROJ_MHD", RAM3_MHD_LOCK, RAM3_MHD_OUTCOME, commands, sizeof commands / sizeof commands[0],
    engines, sizeof engines / sizeof engines[0], 0, &active_map
};
