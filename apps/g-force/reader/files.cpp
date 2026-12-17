// SPDX-License-Identifier: GPL-3.0-only
// the RAM files the G-Force reader shares with its page; the lock is the one every reader takes
#include "apps/g-force/ram_files.h"
#include "platform/sport-reader/sport-reader.h"

const sport::Files sport::files = {RAM3_G_FORCE_LOCK, RAM3_G_FORCE_WANT, RAM3_G_FORCE_DID, RAM3_G_FORCE_DID ".new",
                                   NULL};

const sport::Channel sport::channels[] = {
    {0x12, 0x4807, 2}, {0x12, 0x4AB1, 2}, {0x12, 0x4300, 1}, {0x12, 0x4402, 2}
};
const unsigned sport::channelCount = sizeof channels / sizeof channels[0];
