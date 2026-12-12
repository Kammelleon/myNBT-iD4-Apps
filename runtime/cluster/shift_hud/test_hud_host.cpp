// SPDX-License-Identifier: GPL-3.0-only
// verify lane-row wire bytes, interrupted rendering and command limits
#include "runtime/cluster/shift_hud/shift_hud.h"
#include <assert.h>
#include <string.h>
#include <vector>

namespace {

struct Fake {
    std::vector<shift::Command> sent;
    unsigned interrupt;
    bool bmw, phone, phone_interrupt;
    Fake() : interrupt(99), bmw(false), phone(false), phone_interrupt(false) {}
};

bool send(void* context, const shift::Command& command, bool)
{
    Fake& fake = *static_cast<Fake*>(context);
    if (fake.sent.size() == fake.interrupt) {
        fake.phone = fake.phone_interrupt;
        fake.bmw = !fake.phone_interrupt;
    }
    if (fake.phone || fake.bmw) return false;
    fake.sent.push_back(command);
    return true;
}

void equals(const shift::Command& command, unsigned function, const uint8_t* bytes, size_t length)
{
    assert(command.function == function && command.length == length);
    assert(memcmp(command.bytes, bytes, length) == 0);
}

void pictures()
{
    shift::Hud hud;
    Fake fake;
    hud.render(shift::Three, false, send, &fake);
    assert(fake.sent.empty());
    hud.render(shift::Three, true, send, &fake);
    assert(fake.sent.size() == 6);
    const uint8_t colour[] = {0, 0x23, 2};
    const uint8_t row_up[] = {0, 0x23, 1};
    const uint8_t parent_up[] = {0, 0x17, 1};
    const uint8_t first[] = {
        0, 0x23, 0x5a, 0, 3, 4, 0, 6, 0, 6, 0, 92, 0, 6, 0, 92, 0, 33, 0, 6, 0, 33
    };
    const uint8_t second[] = {
        0, 0x23, 0x5a, 1, 3, 4, 0, 98, 0, 6, 0, 184, 0, 6, 0, 184, 0, 33, 0, 98, 0, 33
    };
    const uint8_t third[] = {
        0, 0x23, 0x5a, 2, 3, 4, 0, 190, 0, 6, 1, 20, 0, 6, 1, 20, 0, 33, 0, 190, 0, 33
    };
    const uint8_t cue[] = {
        0, 0x23, 0x5a, 3, 3, 4, 0, 6, 0, 6, 1, 20, 0, 6, 1, 20, 0, 33, 0, 6, 0, 33
    };
    equals(fake.sent[0], 0x21b, colour, sizeof colour);
    equals(fake.sent[1], 0x21d, first, sizeof first);
    equals(fake.sent[2], 0x21d, second, sizeof second);
    equals(fake.sent[3], 0x21d, third, sizeof third);
    equals(fake.sent[4], 0x204, row_up, sizeof row_up);
    equals(fake.sent[5], 0x204, parent_up, sizeof parent_up);
    hud.render(shift::Three, true, send, &fake);
    assert(fake.sent.size() == 6);
    hud.render(shift::Cue, true, send, &fake);
    assert(fake.sent.size() == 10);
    equals(fake.sent.back(), 0x21d, cue, sizeof cue);
    hud.render(shift::Three, true, send, &fake);
    assert(fake.sent.size() == 14);
    equals(fake.sent.back(), 0x21d, third, sizeof third);
}

void takeoverAndCleanup()
{
    for (unsigned source = 0; source < 2; ++source) {
        for (unsigned after = 0; after <= 5; ++after) {
            shift::Hud hud;
            Fake fake;
            fake.interrupt = after;
            fake.phone_interrupt = source != 0;
            hud.render(shift::Three, true, send, &fake);
            assert(fake.sent.size() == after);
            hud.abandon();
            hud.render(shift::Blank, false, send, &fake);
            hud.render(shift::Cue, false, send, &fake);
            assert(fake.sent.size() == after);
        }
    }
    shift::Hud hud;
    Fake fake;
    hud.render(shift::One, true, send, &fake);
    assert(fake.sent.size() == 4);
    fake.sent.clear();
    hud.render(shift::Blank, true, send, &fake);
    const uint8_t row_down[] = {0, 0x23, 0};
    const uint8_t parent_down[] = {0, 0x17, 0};
    const uint8_t remove[] = {0, 0x23, 0x5a, 0, 0x5a, 0};
    assert(fake.sent.size() == 3);
    equals(fake.sent[0], 0x204, row_down, sizeof row_down);
    equals(fake.sent[1], 0x204, parent_down, sizeof parent_down);
    equals(fake.sent[2], 0x21f, remove, sizeof remove);
    hud.render(shift::Blank, true, send, &fake);
    assert(fake.sent.size() == 3);
}

void pending()
{
    shift::Pending flight;
    shift::Command command = shift::query(shift::Parent);
    const uint32_t now_ms = 0xfffffffe;
    const int query = flight.reserve(command, now_ms, false);
    const uint8_t response[] = {0, 0x17, 1, 0};
    assert(flight.match(0x205, response, sizeof response, 3) == query);
    assert(flight.match(0x205, response, 3, 3) < 0 && flight.match(0x205, response, sizeof response, 600) < 0);
    assert(flight.reserve(command, now_ms, false) < 0);
    flight.erase(query);
    assert(flight.match(0x205, response, sizeof response, 3) < 0);
    command.function = shift::Polygon;
    for (unsigned i = 0; i < shift::Pending::capacity; ++i) {
        command.bytes[1] = i;
        const int slot = flight.reserve(command, now_ms, false);
        if (i < shift::Pending::normal_limit) assert(slot >= 0);
        else assert(slot < 0 && flight.reserve(command, now_ms, true) >= 0);
    }
    command.bytes[1] = 30;
    assert(flight.reserve(command, now_ms, true) < 0);
    assert(!flight.expire(3));
    assert(flight.expire(600) && flight.used == 0);
}

} // namespace

int main()
{
    pictures();
    takeoverAndCleanup();
    pending();
}
