// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// diagnostic wire format and single request tracking
#include "platform/most-dsi/tunnel/tunnel.h"
#include <time.h>

namespace nbt {
namespace tunnel {
namespace {

unsigned be16(const uint8_t* p) { return (unsigned(p[0]) << 8) | p[1]; }

Reply negative(Status layer, uint8_t nrc) {
    Reply reply(nrc == 0x78 ? Pending : layer);
    reply.nrc = nrc;
    return reply;
}

}

most::Msg request(Read read, uint16_t target) {
    most::Msg msg = most::Msg();
    msg.dst = target;
    msg.fblock = kBlock;
    msg.inst = kInstance;
    msg.fkt = kFunction;
    msg.varTag = 1;
    msg.hdrTag = 0xFFFF;
    const uint8_t bytes[] = {0x63, 0xF0, 0x31, 1, 0x0F, 0x0B, read.ecu, 0, 3,
                             0x22, uint8_t(read.did >> 8), uint8_t(read.did)};
    msg.data.assign(bytes, bytes + sizeof bytes);
    return msg;
}

Reply decode(Read read, uint16_t target, uint16_t device, const most::View& frame) {
    if (!target || !device || frame.src != target || frame.dst != device || frame.fblock != kBlock ||
        frame.inst != kInstance || frame.fkt != kFunction || frame.op != kReplyOp) return Reply();

    const uint8_t* p = frame.data;
    const size_t len = frame.len;
    if (!p || len < 5 || p[0] != 0xF0 || p[1] != 0x63) return Reply();
    if (len == 5 && p[2] == 0x7F && p[3] == 0x31) return negative(OuterNegative, p[4]);
    if (len < 9 || p[2] != 0x71 || p[3] != 1 || be16(p + 4) != 0x0F0B || p[6] != read.ecu) return Reply();

    const size_t size = be16(p + 7);
    if (size != len - 9) return Reply();
    if (size == 3 && p[9] == 0x7F && p[10] == 0x22) return negative(InnerNegative, p[11]);
    if (size != 5 || p[9] != 0x62 || be16(p + 10) != read.did) return Reply();
    Reply reply(Positive);
    reply.raw = be16(p + 12);
    return reply;
}

long long monotonicMs() {
    struct timespec time;
    if (clock_gettime(CLOCK_MONOTONIC, &time) != 0) return -1;
    return time.tv_sec * 1000LL + time.tv_nsec / 1000000;
}

bool Flight::begin(Read read, uint16_t target, uint16_t device, long long now_ms) {
    if (active_ || !target || !device || now_ms < 0) return false;
    read_ = read;
    target_ = target;
    device_ = device;
    sent_ms_ = now_ms;
    until_ms_ = now_ms + kAnswerMs;
    reply_ = Reply();
    active_ = true;
    return true;
}

void Flight::receive(const most::View& frame, long long now_ms) {
    if (!active_ || now_ms < sent_ms_ || expired(now_ms)) return;
    Reply reply = decode(read_, target_, device_, frame);
    if (reply.status == Waiting) return;
    if (reply.status == Pending) {
        ++reply_.pending;
        until_ms_ = sent_ms_ + kPendingMs;
        return;
    }
    reply.pending = reply_.pending;
    reply.took_ms = int(now_ms - sent_ms_);
    reply_ = reply;
    active_ = false;
}

Reply Flight::poll(long long now_ms) {
    if (active_ && expired(now_ms)) {
        reply_.status = Timeout;
        active_ = false;
    }
    return reply_;
}

}
}
