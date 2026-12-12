// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// MOST diagnostic read framing and deadlines
#ifndef NBT_MOST_TUNNEL_H
#define NBT_MOST_TUNNEL_H

#include "platform/most-dsi/most/msg.hpp"

namespace nbt {
namespace tunnel {

enum { kBlock = 0x06, kInstance = 0xF0, kFunction = 0x050, kKey = 0x06F0, kReplyOp = 0xC };
enum { kAnswerMs = 2000, kPendingMs = 5000 };
enum Status { Waiting, Positive, OuterNegative, InnerNegative, Pending, Timeout, LinkFailure };

struct Reply {
    Status status;
    unsigned raw, nrc, pending;
    int took_ms;
    explicit Reply(Status status = Waiting) : status(status), raw(0), nrc(0), pending(0), took_ms(0) {}
};

struct Read {
    uint8_t ecu;
    uint16_t did;
};

most::Msg request(Read read, uint16_t target);
Reply decode(Read read, uint16_t target, uint16_t device, const most::View& frame);
long long monotonicMs();

class Flight {
public:
    Flight() : target_(0), device_(0), read_(), sent_ms_(0), until_ms_(0), active_(false) {}
    bool begin(Read read, uint16_t target, uint16_t device, long long now_ms);
    void receive(const most::View& frame, long long now_ms);
    Reply poll(long long now_ms);
    void cancel() { active_ = false; }
    bool expired(long long now_ms) const { return now_ms >= until_ms_; }

private:
    uint16_t target_, device_;
    Read read_;
    long long sent_ms_, until_ms_;
    bool active_;
    Reply reply_;
};

}
}
#endif
