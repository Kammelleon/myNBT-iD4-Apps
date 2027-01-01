// SPDX-License-Identifier: GPL-3.0-only
// the RAM files the reader shares with its page; the lock is the one every reader takes
#include "apps/modo-sovietico/home.h"
#include "apps/modo-sovietico/ram_files.h"
#include "platform/sport-reader/sport-reader.h"

const sport::Files sport::files = {RAM3_MODO_SOVIETICO_LOCK, RAM3_MODO_SOVIETICO_WANT, RAM3_MODO_SOVIETICO_DID,
                                   RAM3_MODO_SOVIETICO_DID ".new", MODO_SOVIETICO_CHANNELS};

// the N55's; the page asks for nothing without the channels file that an install writes
const sport::Channel sport::channels[] = {
    {0x12, 0x4205, 2}, {0x12, 0x4AB0, 2}, {0x12, 0x58EF, 2}, {0x12, 0x4AC4, 2}, {0x12, 0x5889, 2},
    {0x12, 0x5816, 2}, {0x12, 0x580F, 1}, {0x12, 0x4201, 2}, {0x12, 0x4425, 2}, {0x12, 0x586F, 2}
};
const unsigned sport::channelCount = sizeof channels / sizeof channels[0];
