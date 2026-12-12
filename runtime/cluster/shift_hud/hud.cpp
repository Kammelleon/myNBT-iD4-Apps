// SPDX-License-Identifier: GPL-3.0-only
// encode and reconcile the shift light on the 6WB lane row
#include "runtime/cluster/shift_hud/shift_hud.h"

namespace shift {

namespace {

Command visibility(unsigned handle, bool on)
{
    Command command = {Visibility, {0, static_cast<uint8_t>(handle), static_cast<uint8_t>(on)}, 3};
    return command;
}

void word(uint8_t* bytes, unsigned value)
{
    bytes[0] = static_cast<uint8_t>(value >> 8);
    bytes[1] = static_cast<uint8_t>(value);
}

unsigned itemId(unsigned index)
{
    return 0x5a00 + index;
}

Command rectangle(unsigned index)
{
    static const unsigned left[] = {6, 98, 190, 6};
    static const unsigned right[] = {92, 184, 276, 276};
    Command command = {Polygon, {0, Row, 0, 0, 3, 4}, 22};
    word(command.bytes + 2, itemId(index));
    const unsigned points[] = {left[index], 6, right[index], 6, right[index], 33, left[index], 33};
    for (unsigned i = 0; i < 8; ++i) word(command.bytes + 6 + 2 * i, points[i]);
    return command;
}

Command removeItem(unsigned index)
{
    Command command = {Remove, {0, Row}, 6};
    word(command.bytes + 2, itemId(index));
    word(command.bytes + 4, itemId(index));
    return command;
}

} // namespace

Command query(unsigned handle)
{
    Command command = {IsVisible, {0, static_cast<uint8_t>(handle), 1}, 3};
    return command;
}

Hud::Hud() : claimed(false), parent_up(false), row_up(false), white(false), items(0) {}

void Hud::abandon()
{
    *this = Hud();
}

void Hud::render(Picture picture, bool free, Send send, void* context)
{
    if (!claimed) {
        if (!free || picture == Blank) return;
        claimed = true;
    }
    const unsigned target = picture == Cue ? 8u : (1u << picture) - 1;
    const bool cleanup = picture == Blank;
    if (cleanup && row_up) {
        if (!send(context, visibility(Row, false), true)) return;
        row_up = false;
    }
    if (cleanup && parent_up) {
        if (!send(context, visibility(Parent, false), true)) return;
        parent_up = false;
    }
    for (unsigned index = 0; index < 4; ++index) {
        const unsigned bit = 1u << index;
        if (!(items & bit) || (target & bit)) continue;
        if (!send(context, removeItem(index), cleanup)) return;
        items &= ~bit;
    }
    if (cleanup) {
        abandon();
        return;
    }
    if (!white) {
        const Command colour = {Colour, {0, Row, 2}, 3};
        if (!send(context, colour, false)) return;
        white = true;
    }
    for (unsigned index = 0; index < 4; ++index) {
        const unsigned bit = 1u << index;
        if (!(target & bit) || (items & bit)) continue;
        if (!send(context, rectangle(index), false)) return;
        items |= bit;
    }
    if (!row_up) {
        if (!send(context, visibility(Row, true), false)) return;
        row_up = true;
    }
    if (!parent_up) parent_up = send(context, visibility(Parent, true), false);
}

} // namespace shift
