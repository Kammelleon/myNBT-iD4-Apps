// SPDX-License-Identifier: GPL-3.0-only
// arbitrate shift commands and validate terminal replies
namespace {

bool drawingFunction(unsigned function)
{
    switch (function) {
    case shift::Visibility: case shift::Colour: case shift::Polygon: case shift::Remove:
    case shift::Clear: case 0x20e: case 0x210: case 0x219: case 0x21e: case 0x227:
    case 0xc05: case 0xc06: case 0xc09:
        return true;
    default:
        return false;
    }
}

void blockShift(ShiftRuntime& runtime, long long now_ms)
{
    ++runtime.foreign_epoch;
    runtime.foreign_until_ms = now_ms + 20000;
    runtime.visibility[0] = runtime.visibility[1] = -1;
}

bool shiftTap(ShiftRuntime& runtime, const nbt::most::View& m, nbt::most::MsgClass cls)
{
    using namespace nbt::most;
    if (runtime.config.mode != shift::Light || m.fblock != kFb || m.inst != 0 ||
        (cls != kNormal && cls != kNoInfo && cls != kSegFirst)) return false;
    const unsigned device = g_most.deviceId();
    if (m.dst == kKombi && m.src != device && m.op <= kOpStartAck && drawingFunction(m.fkt)) {
        ShiftLock lock(runtime);
        blockShift(runtime, nowMs());
    }
    if (m.src != kKombi || m.dst != device) return false;
    ShiftLock lock(runtime);
    if (m.op == kOpResultAck) {
        const int slot = runtime.pending.match(m.fkt, m.data, m.len, m.rxMs);
        if (slot < 0) return m.fkt == shift::IsVisible;
        runtime.pending.erase(slot);
        const long long now_ms = nowMs();
        if (m.fkt == shift::IsVisible && now_ms >= runtime.foreign_until_ms &&
            now_ms >= runtime.phone_until_ms && m.data[3] <= 1) {
            runtime.visibility[m.data[1] == shift::Row] = m.data[3];
            runtime.visibility_ms = now_ms;
        }
        return true;
    }
    if (m.op != kOpErrorAck && m.op != kOpError) return false;
    for (unsigned i = 0; i < shift::Pending::capacity; ++i) {
        if (!(runtime.pending.used & (1u << i)) || runtime.pending.commands[i].function != m.fkt) continue;
        runtime.failed = true;
        return true;
    }
    return false;
}

bool phoneGuidance()
{
    Nav nav;
    return readNav(nav) && time(0) - nav.mtime < 15 && (nav.status == 1 || nav.status == 3) && aaRunning();
}

struct ShiftTurn {
    ShiftRuntime& runtime;
    uint32_t foreign_epoch, link_epoch, reset_epoch, gear_epoch;
};

bool sendShift(void* context, const shift::Command& command, bool cleanup)
{
    ShiftTurn& turn = *static_cast<ShiftTurn*>(context);
    ShiftRuntime& runtime = turn.runtime;
    if (!cleanup && g_stop) return false;
    if (phoneGuidance()) {
        ShiftLock lock(runtime);
        runtime.phone_until_ms = nowMs() + shift::Pending::timeout_ms;
        return false;
    }
    nbt::most::Msg m;
    m.dst = kKombi; m.src = 0; m.fblock = kFb; m.inst = 0;
    m.fkt = command.function; m.opType = nbt::most::kOpStartResultAck; m.hdrTag = 0xffff;
    m.txType = 4; m.varTag = 1; m.varVal = 0;
    m.data.assign(command.bytes, command.bytes + command.length);
    int slot;
    {
        ShiftLock lock(runtime);
        const long long now_ms = nowMs();
        if (!runtime.available || runtime.link_epoch != turn.link_epoch ||
            runtime.foreign_epoch != turn.foreign_epoch || now_ms < runtime.foreign_until_ms ||
            now_ms < runtime.phone_until_ms ||
            g_most.state() != nbt::most::kUp) return false;
        if (!cleanup && (runtime.failed || (!runtime.demo &&
            (turn.reset_epoch != runtime.input.sample.reset_epoch ||
             turn.gear_epoch != runtime.input.sample.gear_epoch ||
             static_cast<uint32_t>(now_ms) - runtime.input.sample.at_ms > runtime.config.stale_ms))))
            return false;
        slot = runtime.pending.reserve(command, now_ms, cleanup);
        if (slot < 0) return false;
    }
    if (!g_most.send(m)) {
        ShiftLock lock(runtime);
        runtime.pending.erase(slot);
        runtime.failed = true;
        return false;
    }
    usleep(15000);
    return true;
}

} // namespace
