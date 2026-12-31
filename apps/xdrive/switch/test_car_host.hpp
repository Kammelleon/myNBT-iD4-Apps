// SPDX-License-Identifier: GPL-3.0-only
// a pretend car behind the MOST client: its control units answer through the head unit's tunnel
#ifndef APPS_XDRIVE_SWITCH_TEST_CAR_HOST_HPP
#define APPS_XDRIVE_SWITCH_TEST_CAR_HOST_HPP
#include "apps/xdrive/switch/operation.hpp"
#include "platform/idrive/page_runtime.hpp"
#include <assert.h>
#include <string.h>
#include <unistd.h>

using namespace xdrive;

static struct Car {
    uint8_t function, request, off_request, gear, button, speed, refusal;
    unsigned writes, dsc, delay_ms;
    bool keeps, mute_write, cancel_at_speed, cancel_in_send, mute_after, split, of_2012;
    unsigned mute, pending;  // a DID that gets no answer, and one whose unit only asks for more time
    uint8_t silent_unit, service_flags;
} car;

static std::vector<uint8_t> reply(uint8_t unit, const uint8_t* q) {
    const unsigned id = (q[1] << 8) | q[2];
    std::vector<uint8_t> r(q, q + (q[0] == 1 ? 2 : 3));
    r[0] += 0x40;
#define GIVE(...) do { const uint8_t more[] = {__VA_ARGS__}; r.insert(r.end(), more, more + sizeof more); } while (0)
    if (q[0] == 0x2E) {
        ++car.writes;
        if (!car.keeps) {
            car.function = q[3];
            car.request = q[3] ? 0x20 : car.off_request;
        }
        if (car.refusal) return std::vector<uint8_t>{0x7F, 0x2E, car.refusal};
    } else if (id == 0xF150) {
        const unsigned index = unit == stability ? car.dsc : unit == transfer_case ? 0x0F1480 : 0x0F14B0;
        GIVE(uint8_t(index >> 16), uint8_t(index >> 8), uint8_t(index));
    } else if (id == 0xDBE1) GIVE(car.function);
    else if (id == 0x4002) GIVE(9, 0xC4, car.request, 0x0F);
    else if (id == 0x4004) GIVE(2, car.service_flags);
    else if (id == 0xDA27) GIVE(0, car.gear, 0, 0, 0, car.button);
    else if (q[0] == 1 && q[1] == 0x0C) GIVE(0x0A, 0x6C);
    else if (q[0] == 1) {
        if (car.cancel_at_speed) cancelled = 1;
        GIVE(car.speed);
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
    if (!car.of_2012 || minor < 4) attachedCb_(this, user_);
    return true;
}
bool DsiClient::sendRequest(uint32_t id, const std::vector<uint8_t>& p) {
    const uint8_t client[] = {7, 0, 0, 0, 0x63, 0x20}, tunnel[] = {1, 0, 0, 0, 4, 0x10, 0xF0, 6};
    const uint8_t moved[] = {1, 0, 0, 0, 5, 0x10, 0xF0, 6};
    Msg m;
    const bool asked = id == kReqProcessMessage && parseMessage(&p[4], p.size() - 4, m);
    const bool write = asked && m.data[9] == 0x2E;
    // the driver changes their mind, or the tunnel its address, as the message is about to leave
    if (write && car.cancel_in_send) cancelled = 1;
    if (write && lose_route) dataCb_(this, 0, kAttrRegistry, 0, moved, sizeof moved, user_);
    if (!passes()) return false;
    if (id == kReqRegisterClient) dataCb_(this, 0, kInfoClientResponse, 0, client, sizeof client, user_);
    if (id == kReqRegisterDevCtrls) dataCb_(this, 0, kAttrRegistry, 0, tunnel, sizeof tunnel, user_);
    if (!asked) return true;
    if (car.delay_ms) usleep(car.delay_ms * 1000);
    const std::vector<uint8_t> uds = reply(m.data[6], &m.data[9]);
    const unsigned did = m.data[9] == 0x22 ? (m.data[10] << 8) | m.data[11] : 0;
    if ((write && car.mute_write) || (did && did == car.mute) || m.data[6] == car.silent_unit) return true;
    if (did == 0xDBE1 && car.mute_after && car.writes) return true;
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
        const std::vector<uint8_t> all = m.data;
        // the head unit passes a longer reply on in parts: the first is 19, the last 21
        for (unsigned part = car.split ? 0 : 2; part < 3; part += 2) {
            const size_t half = car.split ? all.size() / 2 : 0;
            m.txType = car.split;
            m.varVal = car.split ? 19 + part : 0;
            m.data.assign(all.begin() + (part ? half : 0), part ? all.end() : all.begin() + half);
            const std::vector<uint8_t> message = buildMessage(m);
            dataCb_(this, 0, kInfoMessage, 0, &message[0], message.size(), user_);
        }
        m.data = all;
    }
    return true;
}
}

using page_runtime::now_ms;

// true when every question was answered, so that nothing can come late
static bool run(const char* expected, bool on, unsigned writes, unsigned time_ms = 5000, bool manual = false) {
    Tunnel* tunnel = new Tunnel("TEST");
    assert(tunnel->open(now_ms() + 4000));
    Operation operation(*tunnel, on, now_ms() + time_ms, manual);
    const std::string outcome = operation.run();
    // a way lost while sending is noticed by either thread, and nothing has left in both cases
    const bool lost = lose_route && !car.writes && (outcome == "no-link" || outcome == "unconfirmed");
    if ((outcome != expected && !lost) || car.writes != writes) {
        printf("expected %s, found %s after %u writes\n", expected, outcome.c_str(), car.writes);
        assert(false);
    }
    cancelled = 0;
    return !tunnel->quietFrom();
}

static void park(uint8_t function, uint8_t request) {
    car = Car();
    car.function = function;
    car.request = request;
    car.off_request = 0xE8;
    car.gear = 1;
    car.dsc = 0x0F1BD0;
}
#endif
