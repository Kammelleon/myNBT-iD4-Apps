// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// exercise registration and synchronous sends through a fake MOST client
#include "platform/most-dsi/tunnel/transport/transport.h"
#include <assert.h>
#include <atomic>
#include <stdio.h>
#include <time.h>
#include <unistd.h>

namespace {
namespace most = nbt::most;
using namespace nbt::tunnel;

most::InfoTapCb registry;
most::LinkCb link_callback;
void* context;
std::atomic<long long> clock_ms(1000);
std::atomic<unsigned> sends(0);
std::atomic<bool> blocked(false), permitted(true);
std::atomic<most::LinkState> link_state(most::kRegistering);

void announce(uint16_t first, uint16_t second = 0) {
    std::vector<uint8_t> data;
    most::putLe32(data, second ? 2 : 1);
    most::putLe16(data, first);
    most::putLe16(data, kKey);
    if (second) {
        most::putLe16(data, second);
        most::putLe16(data, kKey);
    }
    registry(most::kAttrRegistry, &data[0], data.size(), context);
}

bool permit(void*) { return permitted; }

Reply awaitReply(Transport& t) {
    for (int i = 0; i < 1000; ++i) {
        const Reply reply = t.poll(clock_ms);
        if (reply.status != Waiting) return reply;
        usleep(1000);
    }
    assert(false);
    return Reply();
}
}

extern "C" int __wrap_clock_gettime(clockid_t, struct timespec* time) {
    const long long now_ms = clock_ms;
    time->tv_sec = now_ms / 1000;
    time->tv_nsec = (now_ms % 1000) * 1000000;
    return 0;
}

namespace nbt {
DsiClient::DsiClient() {}

namespace most {
Client::Client() {}
bool Client::start(const char*) { return true; }
LinkState Client::state() const { return link_state; }
unsigned Client::deviceId() const { return 0x5001; }
bool Client::setInfoTap(InfoTapCb cb, void* user) { registry = cb; context = user; return true; }
bool Client::addLinkListener(LinkCb cb, void* user) { assert(user == context); link_callback = cb; return true; }
bool Client::addDevCtrl(uint16_t key) { assert(key == 0x06F0); return true; }
bool Client::addRoute(uint8_t block, int inst, int fkt, int op, Handler callback, void* user) {
    assert(block == 6 && inst == 0xF0 && fkt == 0x050 && op == 0xC);
    return router_.add(block, inst, fkt, op, callback, user);
}

bool Client::send(const Msg& msg) {
    assert(msg.dst == 0x120 && msg.data[6] == 0x18 && msg.data[10] == 0xDA && msg.data[11] == 0x12);
    const uint8_t bytes[] = {0xF0, 0x63, 0x71, 1, 0x0F, 0x0B, 0x18, 0, 5, 0x62, 0xDA, 0x12, 0, 0x4A};
    const View frame = {0, 1, 0, 0x5001, 0x120, 6, 0xF0, 0x050, 0xC, 0, bytes, sizeof bytes, 0};
    router_.dispatch(frame);
    ++sends;
    while (blocked) usleep(1000);
    return true;
}
}
}

int main() {
    const Read oil = {0x18, 0xDA12};
    static Transport first(&permit, NULL);
    assert(first.start());
    assert(first.connection() == Connecting);
    assert(!first.submit(oil, clock_ms));
    announce(0x120);
    assert(first.connection() == Connecting);
    link_state = most::kUp;
    link_callback(most::kUp, context);
    assert(first.connection() == Ready);
    permitted = false;
    assert(first.submit(oil, clock_ms));
    assert(awaitReply(first).status == LinkFailure && sends == 0);
    permitted = true;
    assert(first.submit(oil, clock_ms));
    assert(!first.submit(oil, clock_ms));
    assert(awaitReply(first).status == Positive && sends == 1);

    clock_ms = 6000;
    blocked = true;
    assert(first.submit(oil, clock_ms));
    for (int i = 0; i < 1000 && sends < 2; ++i) usleep(1000);
    assert(sends == 2 && first.poll(7999).status == Waiting);
    clock_ms = 8000;
    assert(first.poll(clock_ms).status == LinkFailure);
    assert(!first.submit(oil, clock_ms) && first.connection() == Disconnected);
    first.halt();
    blocked = false;

    static Transport ambiguous(NULL, NULL);
    assert(ambiguous.start());
    announce(0x120, 0x121);
    assert(ambiguous.connection() == Disconnected);
    ambiguous.halt();

    static Transport changed(NULL, NULL);
    assert(changed.start());
    announce(0x120);
    assert(changed.connection() == Ready);
    announce(0x121);
    assert(changed.connection() == Disconnected);
    changed.halt();

    puts("MOST tunnel registration and blocked-send deadline passed");
    fflush(stdout);
    _exit(0);
}
