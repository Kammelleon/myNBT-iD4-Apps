// SPDX-License-Identifier: GPL-3.0-only
// the RAM files the filter reader shares with its page; the lock is the one every reader takes
#include "apps/particulate-filter/home.h"
#include "apps/particulate-filter/ram_files.h"
#include "platform/sport-reader/sport-reader.h"

const sport::Files sport::files = {RAM3_FILTER_LOCK, RAM3_FILTER_WANT, RAM3_FILTER_DID, RAM3_FILTER_DID ".new",
                                   FILTER_CHANNELS};

// the DDE7's; the page asks for nothing without the channels file that an install writes
const sport::Channel sport::channels[] = {
    {0x12, 0x467E, 4}, {0x12, 0x44C2, 1}, {0x12, 0x44BE, 2}, {0x12, 0x44EF, 2}, {0x12, 0x44F8, 2}, {0x12, 0x44BF, 4},
    {0x12, 0x44C7, 2}, {0x12, 0x44B8, 2},
    {0x12, 0x44D1, 4}, {0x12, 0x44D2, 4}, {0x12, 0x44D3, 4}, {0x12, 0x44D4, 4}, {0x12, 0x44D5, 4},
    // for the popup, any width: regeneration runs (bit 0), requested, requested on older units
    {0x12, 0x5372, 0}, {0x12, 0x44BB, 0}, {0x12, 0x0404, 0}
};
const unsigned sport::channelCount = sizeof channels / sizeof channels[0];
