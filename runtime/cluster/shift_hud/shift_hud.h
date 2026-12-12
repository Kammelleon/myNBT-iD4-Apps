// SPDX-License-Identifier: GPL-3.0-only
// lane-row commands and ownership for the shift renderer
#ifndef NBT_CLUSTER_SHIFT_HUD_H
#define NBT_CLUSTER_SHIFT_HUD_H

#include "runtime/cluster/shift/shift.h"

namespace shift {

enum { Parent = 0x17, Row = 0x23, Visibility = 0x204, IsVisible = 0x205,
       Colour = 0x21b, Polygon = 0x21d, Remove = 0x21f, Clear = 0x220 };

struct Command {
    uint16_t function;
    uint8_t bytes[22];
    size_t length;
};

Command query(unsigned handle);
typedef bool (*Send)(void* context, const Command& command, bool cleanup);

struct Hud {
    bool claimed, parent_up, row_up, white;
    unsigned items;
    Hud();
    void abandon();
    void render(Picture picture, bool free, Send send, void* context);
};

struct Pending {
    enum { capacity = 16, normal_limit = 10, timeout_ms = 600 };
    Command commands[capacity];
    uint32_t sent_ms[capacity];
    unsigned used;
    Pending();
    int reserve(const Command& command, uint32_t now_ms, bool cleanup);
    void erase(unsigned slot);
    int match(unsigned function, const uint8_t* bytes, size_t length, uint32_t now_ms) const;
    bool expire(uint32_t now_ms);
};

} // namespace shift

#endif
