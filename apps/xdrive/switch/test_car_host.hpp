// SPDX-License-Identifier: GPL-3.0-only
// a pretend car behind the MOST client: its control units answer through the head unit's tunnel
#ifndef APPS_XDRIVE_SWITCH_TEST_CAR_HOST_HPP
#define APPS_XDRIVE_SWITCH_TEST_CAR_HOST_HPP
#include "apps/xdrive/switch/operation.hpp"
#include <string.h>
#include <unistd.h>

using namespace xdrive;

static struct Car {
    uint8_t function, request, off_request, gear, speed, refusal;
    unsigned writes, dsc, delay_ms;
    bool keeps, mute_write, cancel_at_speed, cancel_in_send, mute_after;
    unsigned mute, pending;  // a DID that gets no answer, and one whose unit only asks for more time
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
    else if (id == 0x4004) GIVE(2, 0);
    else if (id == 0xDA27) GIVE(0, car.gear, 0, 0, 0, 0);
    else if (q[0] == 1 && q[1] == 0x0C) GIVE(0x0A, 0x6C);
    else if (q[0] == 1) {
        if (car.cancel_at_speed) cancelled = 1;
        GIVE(car.speed);
    }
    return r;
}

namespace nbt {
DsiClient::DsiClient() : gate_(NULL), withheld_(false) {}
namespace most {
static Handler handler;
static void* handled;
Client::Client() {}
bool Client::setInfoTap(InfoTapCb cb, void* user) { infoTap_ = cb; infoTapUser_ = user; return true; }
bool Client::addLinkListener(LinkCb cb, void* user) { listeners_[0].cb = cb; listeners_[0].user = user; return true; }
static bool lose_route;
bool Client::addDevCtrl(uint16_t key) { return key == 0x06F0; }
bool Client::addRoute(uint8_t, int, int, int, Handler h, void* user) { handler = h; handled = user; return true; }
unsigned Client::deviceId() const { return 0x2063; }
LinkState Client::state() const { return kUp; }
bool Client::start(const char*) {
    const uint8_t registry[] = {1, 0, 0, 0, 4, 0x10, 0xF0, 6};
    infoTap_(kAttrRegistry, registry, sizeof registry, infoTapUser_);
    listeners_[0].cb(kUp, listeners_[0].user);
    return true;
}
bool Client::send(const Msg& m) {
    // the driver changes their mind after the program looked, as the message is about to leave
    if (m.data[9] == 0x2E && car.cancel_in_send) cancelled = 1;
    if (m.data[9] == 0x2E && lose_route) {
        const uint8_t moved[] = {1, 0, 0, 0, 5, 0x10, 0xF0, 6};
        infoTap_(kAttrRegistry, moved, sizeof moved, infoTapUser_);
    }
    if (!dsi_.passes()) return false;
    if (car.delay_ms) usleep(car.delay_ms * 1000);
    const std::vector<uint8_t> uds = reply(m.data[6], &m.data[9]);
    const unsigned id = m.data[9] == 0x22 ? (m.data[10] << 8) | m.data[11] : 0;
    if ((m.data[9] == 0x2E && car.mute_write) || (id && id == car.mute)) return true;
    if (id == 0xDBE1 && car.mute_after && car.writes) return true;
    if (id && id == car.pending) {
        const uint8_t later[] = {0xF0, 0x63, 0x7F, 0x31, 0x78};
        const View wait = {0, 1, 0, 0x2063, 0x1004, 6, 0xF0, 0x050, 0xC, 0, later, sizeof later, 0};
        handler(wait, handled);
        return true;
    }
    const uint8_t routine[] = {0xF0, 0x63, 0x71, 1, 0x0F, 0x0B, m.data[6], 0, uint8_t(uds.size())};
    std::vector<uint8_t> all(routine, routine + sizeof routine);
    all.insert(all.end(), uds.begin(), uds.end());
    View view = {0, 1, 0, 0x2063, 0x1004, 6, 0xF0, 0x050, 0xC, 0, &all[0], all.size(), 0};
    // an answer for someone else, then the one that belongs to the question
    view.dst = 0x2064;
    handler(view, handled);
    view.dst = 0x2063;
    handler(view, handled);
    return true;
}
}
}
#endif
