// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// wire matching and deadline checks on a fake clock
#include "platform/most-dsi/tunnel/tunnel.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

using namespace nbt::tunnel;
namespace most = nbt::most;

namespace {
const Read oil = {0x18, 0xDA12};
const uint16_t sender = 0x120, device = 0x5001;

most::View view(const uint8_t* bytes, size_t size) {
    most::View frame = most::View();
    frame.src = sender;
    frame.dst = device;
    frame.fblock = kBlock;
    frame.inst = kInstance;
    frame.fkt = kFunction;
    frame.op = kReplyOp;
    frame.data = bytes;
    frame.len = size;
    return frame;
}

Reply parse(const most::View& frame) { return decode(oil, sender, device, frame); }

void testRequest() {
    const most::Msg msg = request(oil, sender);
    const uint8_t bytes[] = {0x63, 0xF0, 0x31, 1, 0x0F, 0x0B, 0x18, 0, 3, 0x22, 0xDA, 0x12};
    assert(msg.src == 0 && msg.dst == sender && msg.fblock == 0x06 && msg.inst == 0xF0 && msg.fkt == 0x050);
    assert(msg.opType == 0 && msg.txType == 0 && msg.varTag == 1 && msg.varVal == 0 && msg.hdrTag == 0xFFFF);
    assert(msg.data.size() == sizeof bytes && memcmp(&msg.data[0], bytes, sizeof bytes) == 0);
    const Read other = {0x12, 0x4205};
    const most::Msg other_msg = request(other, sender);
    assert(other_msg.data[6] == 0x12 && other_msg.data[10] == 0x42 && other_msg.data[11] == 0x05);
}

void testPositive() {
    uint8_t data[] = {0xF0, 0x63, 0x71, 1, 0x0F, 0x0B, 0x18, 0, 5, 0x62, 0xDA, 0x12, 0, 0, 0};
    const most::View good = view(data, 14);
    for (unsigned raw = 0; raw < 65536; ++raw) {
        data[12] = raw >> 8;
        data[13] = raw & 255;
        const Reply reply = parse(good);
        assert(reply.status == Positive && reply.raw == raw);
    }
    for (size_t len = 0; len < 14; ++len) assert(parse(view(data, len)).status == Waiting);
    assert(parse(view(data, 15)).status == Waiting);
    for (size_t i = 0; i < 12; ++i) {
        data[i] ^= 1;
        assert(parse(good).status == Waiting);
        data[i] ^= 1;
    }
    most::View wrong = good;
    wrong.src++;
    assert(parse(wrong).status == Waiting);
    wrong = good;
    wrong.dst++;
    assert(parse(wrong).status == Waiting);
    wrong = good;
    wrong.op++;
    assert(parse(wrong).status == Waiting);
    wrong = good;
    wrong.fblock++;
    assert(parse(wrong).status == Waiting);
    wrong = good;
    wrong.inst++;
    assert(parse(wrong).status == Waiting);
    wrong = good;
    wrong.fkt++;
    assert(parse(wrong).status == Waiting);
}

void testNegatives() {
    uint8_t outer[] = {0xF0, 0x63, 0x7F, 0x31, 0x25, 0};
    uint8_t inner[] = {0xF0, 0x63, 0x71, 1, 0x0F, 0x0B, 0x18, 0, 3, 0x7F, 0x22, 0x31};
    Reply reply = parse(view(outer, 5));
    assert(reply.status == OuterNegative && reply.nrc == 0x25);
    assert(parse(view(outer, 6)).status == Waiting);
    reply = parse(view(inner, sizeof inner));
    assert(reply.status == InnerNegative && reply.nrc == 0x31);
    inner[10] = 0x31;
    assert(parse(view(inner, sizeof inner)).status == Waiting);
    outer[3] = 0x22;
    assert(parse(view(outer, 5)).status == Waiting);
    outer[3] = 0x31;
    outer[4] = inner[11] = 0x78;
    inner[10] = 0x22;
    assert(parse(view(outer, 5)).status == Pending && parse(view(inner, sizeof inner)).status == Pending);
}

void testFlight() {
    const uint8_t positive[] = {0xF0, 0x63, 0x71, 1, 0x0F, 0x0B, 0x18, 0, 5, 0x62, 0xDA, 0x12, 0, 0x4A};
    const uint8_t pending[] = {0xF0, 0x63, 0x7F, 0x31, 0x78};
    const most::View pos = view(positive, sizeof positive), pend = view(pending, sizeof pending);
    Flight flight;
    assert(flight.begin(oil, sender, device, 0));
    assert(!flight.begin(oil, sender, device, 1));
    flight.receive(pend, 1999);
    assert(flight.poll(2000).status == Waiting && flight.poll(2000).pending == 1);
    flight.receive(pos, 4999);
    const Reply reply = flight.poll(5000);
    assert(reply.status == Positive && reply.raw == 0x4A && reply.pending == 1 && reply.took_ms == 4999);

    assert(flight.begin(oil, sender, device, 6000));
    flight.receive(pend, 6500);
    flight.receive(pend, 10999);
    assert(flight.poll(10999).status == Waiting);
    flight.receive(pos, 11000);
    assert(flight.poll(11000).status == Timeout && flight.poll(11000).pending == 2);

    assert(flight.begin(oil, sender, device, 12000));
    flight.receive(pend, 14000);
    assert(flight.poll(14000).status == Timeout && flight.poll(14000).pending == 0);
}
}

int main() {
    testRequest();
    testPositive();
    testNegatives();
    testFlight();
    puts("MOST tunnel wire and deadlines passed");
}
