// SPDX-License-Identifier: GPL-3.0-only
// a value inside a longer reply: its line in the channels file, the reply through the tunnel, and lost blocks
#include "platform/sport-channels/sport-channels.hpp"
#include "platform/sport-reader/group.hpp"
#include <assert.h>
#include <unistd.h>

const sport::Channel sport::channels[] = {{0x12, 0x4841, 2}, {0x12, 0x42C8, 2}, {0x12, 0x4023, 1}};
const unsigned sport::channelCount = 3;

using namespace sport;

enum { block = 2, lists = 3, blocks = 4, every = 7 };

static const char table_text[] =
    "12 4841 2 0.15259 1 0 0 list\n12 42C8 2 0.091554 1 0 0 list\n12 4023 1 1 1 0 0 at=17\n";

static void lines() {
    ChannelScale table[3];
    assert(parseChannels(table_text, table, 3) && table[block].place == 18 && !table[0].place && !table[block].listed);
    const char* const wrong[] = {"12 4023 1 1 1 0 0 at=x\n", "12 4023 1 1 1 0 0 at=\n", "12 4023 1 1 1 0 0 at=251\n",
                                 "12 4023 1 1 1 0 0 list at=17\n"};
    for (unsigned i = 0; i < 4; ++i) assert(!parseChannels(wrong[i], table, 1));
    const char* const path = "sport-blocks.test";
    FILE* file = fopen(path, "w");
    assert(file && fputs(table_text, file) >= 0 && !fclose(file) && loadTable(path) && !unlink(path));
    assert(listedChannels() == lists && blockPlace(block) == 18 && !blockPlace(0));
}

static void replies() {
    uint8_t reply[9 + 3 + 28] = {0xF0, 0x63, 0x71, 1, 0x0F, 0x0B, 0x12, 0, 31, 0x62, 0x40, 0x23};
    for (unsigned i = 0; i < 28; ++i) reply[12 + i] = uint8_t(100 + i);
    reply[12 + 17] = 86;
    Reading out;
    assert(decode(block, reply, sizeof reply, out) == kValue && out.raw == 86 && out.bytes == 1);
    // one byte too short
    reply[8] = 3 + 17;
    assert(decode(block, reply, 9 + 3 + 17, out) == kBad);
    const uint8_t no[] = {0xF0, 0x63, 0x71, 1, 0x0F, 0x0B, 0x12, 0, 3, 0x7F, 0x22, 0x31};
    assert(decode(block, no, sizeof no, out) == kRefused && out.nrc == 0x31);
    const Group alone(block, every, 0), pair(0, every, 0), last(1, every, 0);
    assert(alone.block() && !alone.listed() && alone.count() == 1);
    assert(pair.listed() && !pair.block() && pair.count() == 2 && last.listed() && last.count() == 1);
}

// lost blocks never switch the lists off, and a block stays off after three losses between good lists
static void losses() {
    Rotation asleep;
    for (int i = 0; i < 6; ++i) {
        asleep.done(Group(0, lists, 0), false, true);
        asleep.done(Group(block, blocks, 0), false, true);
    }
    assert(!asleep.refused());
    Rotation cut;
    for (int i = 0; i < 3; ++i) {
        assert(!cut.refused());
        cut.done(Group(0, lists, 0), false, false);
        cut.done(Group(block, blocks, 0), false, true);
    }
    assert(cut.refused() == blocks);
}

int main() {
    lines();
    replies();
    losses();
    puts("Values inside a longer reply verified");
}
