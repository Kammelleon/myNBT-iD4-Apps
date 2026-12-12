// SPDX-License-Identifier: GPL-3.0-only
// replay passive status and priority through the cluster wiring
#define main cluster_entry
#include "runtime/cluster/nbt_cluster.cpp"
#undef main
#include <assert.h>

namespace {

namespace most = nbt::most;
long long clock_ms = 100;
unsigned sent, write_count, interrupt_at;
ShiftRuntime* receiver;

most::View status(unsigned source, unsigned function, const uint8_t* bytes, size_t length)
{
    most::View message = most::View();
    message.src = source;
    message.fblock = Vehicle;
    message.fkt = function;
    message.op = most::kOpStatus;
    message.varTag = 2;
    message.data = bytes;
    message.len = length;
    message.rxMs = clock_ms;
    return message;
}

void passiveStatus(ShiftRuntime& runtime)
{
    const uint8_t registry[] = {1, 0, 0, 0, 2, 0x30, 0, 5};
    shiftRegistry(most::kAttrRegistry, registry, sizeof registry, &runtime);
    const uint8_t d[] = {5};
    most::View gear = status(0x3002, Gear, d, sizeof d);
    shiftRoute(gear, &runtime);
    assert(runtime.input.sample.gear == 5 && runtime.input.queued == 1);
    const uint8_t rpm[] = {0x5d, 0xc0};
    most::View speed = status(0x3002, EngineSpeed, rpm, sizeof rpm);
    shiftRoute(speed, &runtime);
    assert(runtime.input.sample.rpm == 6000);
    speed.dst = 0x2020;
    shiftRoute(speed, &runtime);
    assert(runtime.input.stats[0].frames == 1);
    speed.src = 0x3003;
    speed.len = 1;
    shiftRoute(speed, &runtime);
    assert(runtime.input.sample.rpm == 6000);
    speed.src = 0x3002;
    shiftRoute(speed, &runtime);
    assert(runtime.input.sample.rpm == -1 && runtime.input.stats[0].malformed == 1);
    shiftTurn(runtime, false, false);
    assert(sent == 0);
    shiftLink(most::kDetached, &runtime);
    assert(!runtime.input.host && runtime.input.sample.gear == -1);
}

void demoAndPriority(ShiftRuntime& runtime)
{
    shiftLink(most::kUp, &runtime);
    runtime.config.mode = shift::Light;
    runtime.demo = runtime.supported = true;
    runtime.input.started_ms = 0;
    clock_ms = 3300;
    shiftTurn(runtime, true, false);
    assert(sent == 0);
    clock_ms = 4000;
    shiftTurn(runtime, false, false);
    shiftTurn(runtime, false, false);
    assert(sent == 2 && write_count == 0);
    shiftTurn(runtime, false, false);
    assert(runtime.hud.claimed && write_count >= 4);
    const unsigned before = sent;
    shiftTurn(runtime, true, false);
    shiftTurn(runtime, true, true);
    assert(sent == before && !runtime.hud.claimed);

    clock_ms = 12100;
    shiftTurn(runtime, false, false);
    shiftTurn(runtime, false, false);
    interrupt_at = write_count + 1;
    shiftTurn(runtime, false, false);
    assert(write_count == interrupt_at);
    const unsigned during = sent;
    shiftTurn(runtime, false, false);
    shiftTurn(runtime, false, true);
    assert(sent == during && !runtime.hud.claimed);
    interrupt_at = 0;
    clock_ms = 37600;
    for (unsigned i = 0; i < 3; ++i) shiftTurn(runtime, false, false);
    assert(runtime.hud.claimed);
    const unsigned before_exit = write_count;
    shiftExit(runtime, false);
    assert(!runtime.hud.claimed && !runtime.pending.used && write_count > before_exit);
}

} // namespace

extern "C" int __wrap_clock_gettime(clockid_t, struct timespec* seconds)
{
    seconds->tv_sec = clock_ms / 1000;
    seconds->tv_nsec = clock_ms % 1000 * 1000000;
    return 0;
}

extern "C" int __wrap_usleep(useconds_t delay_us)
{
    clock_ms += delay_us / 1000;
    return 0;
}

extern "C" most::LinkState __wrap__ZNK3nbt4most6Client5stateEv(const most::Client*)
{
    return most::kUp;
}

extern "C" unsigned __wrap__ZNK3nbt4most6Client8deviceIdEv(const most::Client*)
{
    return 0x2033;
}

extern "C" bool __wrap__ZN3nbt4most6Client4sendERKNS0_3MsgE(most::Client*, const most::Msg& command)
{
    ++sent;
    std::vector<uint8_t> bytes = command.data;
    if (command.fkt == shift::IsVisible) bytes.push_back(0);
    else ++write_count;
    most::View reply = status(kKombi, command.fkt, &bytes[0], bytes.size());
    reply.fblock = kFb;
    reply.dst = 0x2033;
    reply.op = most::kOpResultAck;
    onMsg(reply, most::kNormal, receiver);
    if (interrupt_at && interrupt_at == write_count) {
        reply.src = 0x2020;
        reply.dst = kKombi;
        reply.op = most::kOpStartResultAck;
        onMsg(reply, most::kNormal, receiver);
    }
    return true;
}

int main()
{
    assert(!startShift(false));
    receiver = &shiftRuntime();
    receiver->config.mode = shift::Listen;
    shiftLink(most::kUp, receiver);
    passiveStatus(*receiver);
    demoAndPriority(*receiver);
}
