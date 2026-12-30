// SPDX-License-Identifier: GPL-3.0-only
// for the tests: a channels file with the scales of all six diesel tables, and raw values that give a reading
#ifndef APPS_PARTICULATE_FILTER_SAMPLE_CHANNELS_HPP
#define APPS_PARTICULATE_FILTER_SAMPLE_CHANNELS_HPP
#include "apps/particulate-filter/filter/filter.hpp"
#include <assert.h>

namespace particulate {

static const char* const sample_channels =
    "12 467E 4 1 1 0 0 list\n12 44C2 1 1 1 0 0 list\n12 44BE 2 0.015259 1 0 0 list\n12 44EF 2 0.031281 1 -50 0 list\n"
    "12 44F8 2 0.045777 1 -1000 0 list\n12 44BF 4 1 1 0 0 list\n12 44C7 2 1 1 0 0 list\n12 44B8 2 1 1 0 0 list\n"
    "12 44D1 4 1 1 0 0 list\n12 44D2 4 1 1 0 0 list\n12 44D3 4 1 1 0 0 list\n12 44D4 4 1 1 0 0 list\n"
    "12 44D5 4 1 1 0 0 list\n"
    "12 5372 0 1 1 0 0\n"
    "12 44BB 0 1 1 0 0\n12 0404 0 1 1 0 0\n";

struct SampleScales {
    sport::ChannelScale scales[file_lines];
    explicit SampleScales(const char* text = sample_channels) {
        assert(sport::parseChannels(text, scales, file_lines));
    }
};

inline unsigned soot_raw(double grams) { return unsigned(grams / 0.015259 + .5); }
inline unsigned exhaust_raw(double celsius) { return unsigned((celsius + 50) / 0.031281 + .5); }
inline unsigned drop_raw(double mbar) { return unsigned((mbar + 1000) / 0.045777 + .5); }

enum { word_idle = 0x100001, word_running = 0x140002 };

// one round of answers in the order the reader brings them
struct Round {
    unsigned raw[channels];
    Round() {
        const unsigned start[channels] = {word_idle, 0, soot_raw(18.4), exhaust_raw(312), drop_raw(24), 286400, 416,
                                          187, 150418000, 150000000, 149628000, 149168000, 148770000};
        for (unsigned i = 0; i < channels; ++i) raw[i] = start[i];
    }
};

}
#endif
