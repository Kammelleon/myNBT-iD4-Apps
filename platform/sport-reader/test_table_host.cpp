// SPDX-License-Identifier: GPL-3.0-only
// the table of the optional DME fallback, for the reader's offline tests
#include "platform/sport-reader/sport-reader.h"

const sport::Files sport::files = {"test-reader.lock", "test-reader-want", "test-reader-did", "test-reader-did.new", 0};

const sport::Channel sport::channels[] = {
    {0x12, 0x4807, 2}, {0x12, 0x4AB1, 2}, {0x12, 0x4300, 1}, {0x12, 0x4402, 2}
};
const unsigned sport::channelCount = sizeof channels / sizeof channels[0];
