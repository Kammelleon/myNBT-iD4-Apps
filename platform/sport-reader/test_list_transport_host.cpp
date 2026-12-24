// SPDX-License-Identifier: GPL-3.0-only
// listed and direct channels through the reader's sending thread, with answers inside and after the send
#include "platform/sport-reader/test_list_bench.hpp"
#include "platform/sport-reader/transport.hpp"
#include "platform/sport-reader/files.hpp"
#include "platform/sport-reader/once.hpp"
#include "platform/sport-reader/route.hpp"

const sport::Files sport::files = {"list.lock", "list-want.tmp", "list-did.tmp", "list-did.tmp.new", 0};

namespace {
namespace most = nbt::most;

most::InfoTapCb registry;
most::LinkCb linked;
void* receiver;
Bench bench;
pthread_mutex_t late_lock = PTHREAD_MUTEX_INITIALIZER;
std::vector<uint8_t> late;
bool answer_late = false;
most::Router* router;

void deliver(const std::vector<uint8_t>& frame) {
    const most::View view = {0, 1, 0, 0x2063, 0x1004, 6, 0xF0, 0x050, 0xC, 1, &frame[0], frame.size(), 0};
    router->dispatch(view);
}

// the other thread that carries an answer once the send has returned
void* carry(void*) {
    for (;;) {
        std::vector<uint8_t> frame;
        pthread_mutex_lock(&late_lock);
        frame.swap(late);
        pthread_mutex_unlock(&late_lock);
        usleep(2000);
        if (!frame.empty()) deliver(frame);
    }
    return NULL;
}

void readAll(Transport& tunnel, unsigned rounds) {
    Samples out;
    Diagnostics log;
    unsigned replies = 0;
    for (unsigned i = 0; i < 6000 && replies < rounds; ++i) {
        Event event;
        bool updated;
        assert(tunnel.poll(kAll, out, updated, event) == kOk);
        if (updated) log.log(stdout, event, kOk);
        replies += updated;
        usleep(1000);
    }
    assert(replies == rounds && complete(out, kAll) && !out.refused);
    assert(out.raw[kBoost] == 6600 && out.raw[kTarget] == 11000 && out.time_ms[kBoost] == out.time_ms[kTarget]);
    assert(out.raw[kRail] == 39000 && out.raw[kRailTarget] == 39300 && out.raw[kOil] == 75);
}
}

namespace nbt {
DsiClient::DsiClient() {}
namespace most {
Client::Client() {}
LinkState Client::state() const { return kUp; }
unsigned Client::deviceId() const { return 0x2063; }
bool Client::start(const char*) {
    const uint8_t record[] = {1, 0, 0, 0, 4, 0x10, 0xF0, 6};
    linked(kUp, receiver);
    registry(kAttrRegistry, record, sizeof record, receiver);
    return true;
}
bool Client::setInfoTap(InfoTapCb cb, void* user) { registry = cb; receiver = user; return true; }
bool Client::addRoute(uint8_t block, int inst, int fkt, int op, Handler cb, void* user) {
    router = &router_;
    return router_.add(block, inst, fkt, op, cb, user);
}
bool Client::addDevCtrl(uint16_t) { return true; }
bool Client::addLinkListener(LinkCb cb, void*) { linked = cb; return true; }

bool Client::send(const Msg& msg) {
    const std::vector<uint8_t> frame = bench.answer(msg.data);
    if (!answer_late) {
        deliver(frame);
        return true;
    }
    pthread_mutex_lock(&late_lock);
    late = frame;
    pthread_mutex_unlock(&late_lock);
    return true;
}
}
}

int main() {
    listEngine();
    static volatile sig_atomic_t stop = 0;
    pthread_t thread;
    assert(!pthread_create(&thread, NULL, &carry, NULL));
    static Transport tunnel;
    assert(tunnel.start(&stop, kAll));
    readAll(tunnel, 6);
    answer_late = true;
    readAll(tunnel, 6);
    stop = 1;
    assert(tunnel.settle());
    puts("Sport reader list transport passed");
    fflush(stdout);
    _exit(0);
}
