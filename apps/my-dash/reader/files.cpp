// SPDX-License-Identifier: GPL-3.0-only
// the RAM files the My BMW reader shares with its page; the lock is the one every reader takes
#include "apps/my-dash/home.h"
#include "apps/my-dash/ram_files.h"
#include "platform/sport-reader/sport-reader.h"

const sport::Files sport::files = {RAM3_DASH_LOCK, RAM3_DASH_WANT, RAM3_DASH_DID, RAM3_DASH_DID ".new", DASH_CHANNELS};

// the N55's in the order of dash::Channel; the page asks for nothing without the channels file that an install writes
const sport::Channel sport::channels[] = {
    {0x12, 0x4205, 2}, {0x12, 0x4AB0, 2}, {0x12, 0x58EF, 2}, {0x12, 0x4AC4, 2}, {0x12, 0x5889, 2}, {0x12, 0x5816, 2},
    {0x12, 0x580F, 1}, {0x12, 0x4201, 2}, {0x12, 0x4425, 2}, {0x18, 0xDA12, 2}, {0x12, 0x586A, 2}, {0x12, 0x4A65, 1},
    {0x19, 0x400B, 1}, {0x12, 0x4310, 2}, {0x12, 0x586F, 2}, {0x12, 0x5862, 2}
};
const unsigned sport::channelCount = sizeof channels / sizeof channels[0];
