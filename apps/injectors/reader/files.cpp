// SPDX-License-Identifier: GPL-3.0-only
// the RAM files the injector reader shares with its page; the lock is the one every reader takes
#include "apps/injectors/home.h"
#include "apps/injectors/ram_files.h"
#include "platform/sport-reader/sport-reader.h"

const sport::Files sport::files = {RAM3_INJECTORS_LOCK, RAM3_INJECTORS_WANT, RAM3_INJECTORS_DID,
                                   RAM3_INJECTORS_DID ".new", INJECTORS_CHANNELS};

// of the DDE7. The page asks for nothing without the channels file that an install writes; it also says that the
// charge is byte 17 of its block.
const sport::Channel sport::channels[] = {
    {0x12, 0x5591, 2}, {0x12, 0x5592, 2}, {0x12, 0x5593, 2}, {0x12, 0x5594, 2}, {0x12, 0x5595, 2}, {0x12, 0x5596, 2},
    {0x12, 0x428D, 2}, {0x12, 0x5956, 1}, {0x12, 0x4023, 1}
};
const unsigned sport::channelCount = sizeof channels / sizeof channels[0];
