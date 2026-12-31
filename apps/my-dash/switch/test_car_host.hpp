// SPDX-License-Identifier: GPL-3.0-only
// a pretend car behind the MOST client: its control units answer through the head unit's tunnel
#ifndef APPS_MY_DASH_SWITCH_TEST_CAR_HOST_HPP
#define APPS_MY_DASH_SWITCH_TEST_CAR_HOST_HPP
#include "apps/my-dash/switch/operation.hpp"
#include <assert.h>
#include <string.h>
#include <unistd.h>

using namespace dash;

static struct Car {
    uint8_t flap, drive, refusal, speed;
    unsigned rpm, writes, delay_ms, short_by;
    bool keeps, mute_write, cancel_in_send;
    unsigned mute, pending;  // a DID that gets no answer, and one whose unit only asks for more time
    std::vector<uint8_t> last;
    uint8_t map, top, software;  // MHD's bytes, and the last byte of the engine unit's index
    bool no_memory;
} car;

// F150 and the memory that MHD reads; empty for anything else
static std::vector<uint8_t> identity(const uint8_t* q) {
    typedef std::vector<uint8_t> Bytes;
    if (q[0] == 0x22 && q[1] == 0xF1) return Bytes{0x62, 0xF1, 0x50, 0x0F, 0x19, car.software};
    if (q[0] != 0x23) return Bytes();
    if (car.no_memory) return Bytes{0x7F, 0x23, 0x31};
    assert(q[1] == 0x24 && !q[6]);
    if (q[2] == 0x80) return q[7] == 4 ? Bytes{0x63, 'M', 'H', 'D', '2'} : Bytes();
    assert(q[2] == 0x8F && q[3] == 0xE8 && !q[4] && q[7] == 1);
    return Bytes{0x63, q[5] == 0x45 ? car.map : q[5] == 0x4B ? car.top : uint8_t(0xEE)};
}

static std::vector<uint8_t> reply(uint8_t unit, const uint8_t* q, size_t size) {
    const std::vector<uint8_t> known = identity(q);
    if (!known.empty()) return known;
    std::vector<uint8_t> r(q, q + (q[0] == 1 ? 2 : 3));
    r[0] += 0x40;
    if (q[0] == 0x2F || q[0] == 0x31) {
        ++car.writes;
        car.last.assign(q, q + size);
        car.last.insert(car.last.begin(), unit);
        if (car.refusal) return std::vector<uint8_t>{0x7F, q[0], car.refusal};
        if (!car.keeps && q[0] == 0x2F && q[1] == 2) car.flap = q[2];
        if (!car.keeps && q[0] == 0x2F && q[1] == 1) car.map = q[2];
        if (!car.keeps && q[0] == 0x31) car.drive = q[5] - 0xC4;
    } else if (q[0] == 1 && q[1] == 0x0D) {
        r.push_back(car.speed);
    } else if (q[0] == 1) {
        r.push_back(uint8_t(car.rpm * 4 >> 8));
        r.push_back(uint8_t(car.rpm * 4));
    } else {
        r.resize(23 - car.short_by, 0x55);
        r[13] = car.drive;
    }
    return r;
}

static bool lose_route;

// the head unit's MOST server in place of the DSI library, so the real client registers and sends
namespace nbt {
using namespace most;
DsiClient::DsiClient()
    : attached_(false), attachedCb_(NULL), dataCb_(NULL), user_(NULL), gate_(NULL), withheld_(false) {}
void DsiClient::putString(std::vector<uint8_t>&, const char*) {}
bool DsiClient::setNotification(uint32_t) { return passes(); }
void DsiClient::setCallbacks(AttachedCb a, DataCb d, void* user) {
    attachedCb_ = a;
    dataCb_ = d;
    user_ = user;
}
bool DsiClient::open(const char*, const char*, int, int minor) {
    (void)minor;
    attachedCb_(this, user_);
    return true;
}
bool DsiClient::sendRequest(uint32_t id, const std::vector<uint8_t>& p) {
    const uint8_t client[] = {7, 0, 0, 0, 0x63, 0x20}, tunnel[] = {1, 0, 0, 0, 4, 0x10, 0xF0, 6};
    const uint8_t moved[] = {1, 0, 0, 0, 5, 0x10, 0xF0, 6};
    Msg m;
    const bool asked = id == kReqProcessMessage && parseMessage(&p[4], p.size() - 4, m);
    const bool write = asked && (m.data[9] == 0x2F || m.data[9] == 0x31);
    // the driver changes their mind, or the tunnel its address, as the message is about to leave
    if (write && car.cancel_in_send) cancelled = 1;
    if (write && lose_route) dataCb_(this, 0, kAttrRegistry, 0, moved, sizeof moved, user_);
    if (!passes()) return false;
    if (id == kReqRegisterClient) dataCb_(this, 0, kInfoClientResponse, 0, client, sizeof client, user_);
    if (id == kReqRegisterDevCtrls) dataCb_(this, 0, kAttrRegistry, 0, tunnel, sizeof tunnel, user_);
    if (!asked) return true;
    if (car.delay_ms) usleep(car.delay_ms * 1000);
    const std::vector<uint8_t> uds = reply(m.data[6], &m.data[9], m.data.size() - 9);
    const unsigned did = m.data[9] == 0x22 ? (m.data[10] << 8) | m.data[11] : 0;
    if ((write && car.mute_write) || (did && did == car.mute)) return true;
    const uint8_t later[] = {0xF0, 0x63, 0x7F, 0x31, 0x78};
    const uint8_t routine[] = {0xF0, 0x63, 0x71, 1, 0x0F, 0x0B, m.data[6], 0, uint8_t(uds.size())};
    m.data.assign(routine, routine + sizeof routine);
    m.data.insert(m.data.end(), uds.begin(), uds.end());
    if (did && did == car.pending) m.data.assign(later, later + sizeof later);
    m.varTag = 2;
    m.src = 0x1004;
    m.opType = kOpStatus;
    // an answer for someone else, then the one that belongs to the question
    for (m.dst = 0x2064; m.dst >= 0x2063; --m.dst) {
        const std::vector<uint8_t> message = buildMessage(m);
        dataCb_(this, 0, kInfoMessage, 0, &message[0], message.size(), user_);
    }
    return true;
}
}
#endif
