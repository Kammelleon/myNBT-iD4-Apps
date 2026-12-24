// SPDX-License-Identifier: GPL-3.0-only
// a diesel's boost through the temporary list, from the transport's thread to the RAM sample
#include "apps/boost-and-torque/reader/continuous_reading.hpp"
#include "platform/fake-engine/fake-engine.hpp"
#include <assert.h>

namespace {
namespace most = nbt::most;
using namespace boost;

most::InfoTapCb registry;
void* receiver;
fake_engine::Engine engine;
bool silent = false;
std::vector<uint8_t> last;

void announce() {
    std::vector<uint8_t> data;
    most::putLe32(data, 1);
    most::putLe16(data, 0x120);
    most::putLe16(data, kKey);
    registry(most::kAttrRegistry, &data[0], data.size(), receiver);
}

Reply read(Transport& tunnel, unsigned did) {
    tunnel.submit(profile().ecu, did, 0, nowMs());
    for (unsigned i = 0; i < 3000; ++i) {
        const Exchange x = tunnel.poll(nowMs());
        if (x.reply.status != kWaiting) return x.reply;
        usleep(1000);
    }
    assert(false);
    return Reply();
}

void both(Transport& tunnel) {
    const Reply live = read(tunnel, 0x4841);
    assert(live.status == kValue && live.pair && live.raw == 10000 && live.other == 32767 && live.step == 3);
    assert(engine.requests == 3 && engine.fills == 1);
    Samples samples;
    samples.accept(0x4841, live);
    assert(samples.live == 10000 && samples.ambient == 32767 && samples.live_ms == samples.ambient_ms);
    assert(millibar(samples.live, samples.ambient) == 525);
    const Reply ambient = read(tunnel, 0x4CF0);
    Samples swapped;
    swapped.accept(0x4CF0, ambient);
    assert(ambient.raw == 32767 && swapped.live == 10000 && swapped.ambient == 32767 && engine.requests == 6);
    Report report(0);
    report.accept(0x4841, live);
}

// a unit that takes one value per list
void single(Transport& tunnel) {
    engine.most = 1;
    const Reply live = read(tunnel, 0x4841);
    assert(live.status == kValue && !live.pair && live.raw == 10000 && engine.requests == 11);
    const Reply ambient = read(tunnel, 0x4CF0);
    assert(ambient.status == kValue && !ambient.pair && ambient.raw == 32767 && engine.requests == 14);
    Samples samples;
    samples.accept(0x4841, live);
    assert(samples.live_ms && !samples.ambient_ms);
}

// a DID outside the profile stays a direct read, and this engine refuses it
void direct(Transport& tunnel) {
    const Reply reply = read(tunnel, 0x4517);
    assert(reply.status == kNegative && reply.reason == 0x31 && !reply.step && engine.requests == 15);
    assert(last.size() == 12 && last[9] == 0x22);
    assert(reportFailure(0x4517, reply) == 5);
}

void silence() {
    static Transport tunnel(NULL, 0);
    assert(tunnel.start());
    announce();
    silent = true;
    const Reply reply = read(tunnel, 0x4841);
    assert(reply.status == kTimeout && reply.step == 1 && reportFailure(0x4841, reply) == 5);
    const long long start_ms = nowMs();
    outlastAnswer("no-stop-file");
    assert(nowMs() - start_ms >= kPendingMs);
    stop = 1;
    outlastAnswer("no-stop-file");
    assert(nowMs() - start_ms < kPendingMs + 1000);
}
}

namespace boost {
volatile sig_atomic_t stop = 0;
}

namespace nbt {
DsiClient::DsiClient() {}
namespace most {
Client::Client() {}
LinkState Client::state() const { return kUp; }
unsigned Client::deviceId() const { return 0x5001; }
bool Client::start(const char*) { return true; }
bool Client::setInfoTap(InfoTapCb cb, void* user) { registry = cb; receiver = user; return true; }
bool Client::addRoute(uint8_t block, int inst, int fkt, int op, Handler cb, void* user) {
    return router_.add(block, inst, fkt, op, cb, user);
}
bool Client::addDevCtrl(uint16_t) { return true; }
bool Client::addLinkListener(LinkCb, void*) { return true; }

bool Client::send(const Msg& msg) {
    last = msg.data;
    if (silent) return true;
    const std::vector<uint8_t> frame = engine.answer(msg.data);
    const View view = {0, 1, 0, 0x5001, 0x120, 6, 0xF0, 0x050, 0xC, 1, &frame[0], frame.size(), 0};
    router_.dispatch(view);
    return true;
}
}
}

int main() {
    engine.word(0x4841, 10000);
    engine.word(0x4CF0, 32767);
    assert(parseProfile("12 4841 0.15259 4CF0 0.030518 list", profile()));
    static Transport tunnel(NULL, 0);
    assert(tunnel.start());
    announce();
    both(tunnel);
    single(tunnel);
    direct(tunnel);
    silence();
    puts("ALL OK");
    fflush(stdout);
    _exit(0);
}
