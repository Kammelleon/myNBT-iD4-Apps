// SPDX-License-Identifier: GPL-3.0-only
// match bounded outstanding HUDTerminal commands to wire replies
#include "runtime/cluster/shift_hud/shift_hud.h"
#include <string.h>

namespace shift {

Pending::Pending() : used(0) {}

int Pending::reserve(const Command& command, uint32_t now_ms, bool cleanup)
{
    unsigned count = 0;
    int slot = -1;
    for (unsigned i = 0; i < capacity; ++i) {
        if (used & (1u << i)) {
            ++count;
            const Command& pending = commands[i];
            if (pending.function == command.function && pending.length == command.length &&
                !memcmp(pending.bytes, command.bytes, command.length)) return -1;
        } else if (slot < 0) {
            slot = static_cast<int>(i);
        }
    }
    if (slot < 0 || (!cleanup && count >= normal_limit)) return -1;
    used |= 1u << slot;
    sent_ms[slot] = now_ms;
    commands[slot] = command;
    return slot;
}

void Pending::erase(unsigned slot)
{
    used &= ~(1u << slot);
}

int Pending::match(unsigned function, const uint8_t* bytes, size_t length, uint32_t now_ms) const
{
    for (unsigned i = 0; i < capacity; ++i) {
        if (!(used & (1u << i)) || now_ms - sent_ms[i] >= timeout_ms) continue;
        const Command& command = commands[i];
        if (command.function != function) continue;
        const size_t extra = function == IsVisible ? 1 : 0;
        if (length == command.length + extra && !memcmp(command.bytes, bytes, command.length)) return i;
    }
    return -1;
}

bool Pending::expire(uint32_t now_ms)
{
    bool timed_out = false;
    for (unsigned i = 0; i < capacity; ++i) {
        if (!(used & (1u << i)) || now_ms - sent_ms[i] < timeout_ms) continue;
        erase(i);
        timed_out = true;
    }
    return timed_out;
}

} // namespace shift
