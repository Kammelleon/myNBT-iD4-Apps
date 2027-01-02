// SPDX-License-Identifier: GPL-3.0-only
// the RAM files the oil pressure reader shares with its page; the lock is the one every reader takes
#include "apps/oil-pressure/home.h"
#include "apps/oil-pressure/ram_files.h"
#include "platform/sport-reader/sport-reader.h"

const sport::Files sport::files = {RAM3_OIL_PRESSURE_LOCK, RAM3_OIL_PRESSURE_WANT, RAM3_OIL_PRESSURE_DID,
                                   RAM3_OIL_PRESSURE_DID ".new", OIL_PRESSURE_CHANNELS};

// the N55's; the page asks for nothing without the channels file that an install writes
const sport::Channel sport::channels[] = {{0x12, 0x586F, 2}, {0x12, 0x4201, 2}, {0x12, 0x4425, 2}, {0x12, 0x5862, 2}};
const unsigned sport::channelCount = sizeof channels / sizeof channels[0];
