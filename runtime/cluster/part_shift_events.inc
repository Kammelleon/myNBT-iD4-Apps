// SPDX-License-Identifier: GPL-3.0-only
// state shared by the shift callbacks and the cluster drawing loop
namespace {

struct ShiftRuntime {
    shift::Config config;
    pthread_mutex_t lock;
    bool demo, available, failed, supported;
    uint32_t foreign_epoch, link_epoch;
    long long foreign_until_ms, phone_until_ms;
    int visibility[2];
    long long visibility_ms;
    ShiftInput input;
    shift::Hud hud;
    shift::Pending pending;
    shift::Stages stages;
    uint32_t drawn_link_epoch, drawn_foreign_epoch;
    bool reported_failure;
};

ShiftRuntime& shiftRuntime()
{
    static ShiftRuntime runtime = {shift::Config(), PTHREAD_MUTEX_INITIALIZER, false, false, false, false,
                                   0, 0, 0, 0, {-1, -1}, 0, ShiftInput(), shift::Hud(), shift::Pending(),
                                   shift::Stages(), 0, 0, false};
    return runtime;
}

class ShiftLock {
public:
    explicit ShiftLock(ShiftRuntime& runtime) : lock_(runtime.lock) { pthread_mutex_lock(&lock_); }
    ~ShiftLock() { pthread_mutex_unlock(&lock_); }
private:
    pthread_mutex_t& lock_;
    ShiftLock(const ShiftLock&);
    ShiftLock& operator=(const ShiftLock&);
};

void shiftRoute(const nbt::most::View& m, void* context)
{
    ShiftRuntime& runtime = *static_cast<ShiftRuntime*>(context);
    ShiftLock lock(runtime);
    if (runtime.available && nbt::most::classify(m) == nbt::most::kNormal)
        runtime.input.receive(m, runtime.config);
}

void shiftRegistry(uint32_t id, const uint8_t* bytes, uint32_t length, void* context)
{
    if (id != nbt::most::kAttrRegistry) return;
    unsigned host = 0;
    if (length >= 4 && nbt::most::rdLe32(bytes) == (length - 4) / 4 && (length - 4) % 4 == 0) {
        for (unsigned i = 4; i < length; i += 4) {
            if (nbt::most::rdLe16(bytes + i + 2) != 0x0500) continue;
            const unsigned address = nbt::most::rdLe16(bytes + i);
            if (host && host != address) {
                host = 0;
                break;
            }
            host = address;
        }
    }
    ShiftRuntime& runtime = *static_cast<ShiftRuntime*>(context);
    ShiftLock lock(runtime);
    if (runtime.input.host != host) {
        runtime.input.host = host;
        runtime.input.invalidate();
    }
}

void shiftLink(nbt::most::LinkState state, void* context)
{
    ShiftRuntime& runtime = *static_cast<ShiftRuntime*>(context);
    ShiftLock lock(runtime);
    runtime.available = state == nbt::most::kUp;
    if (runtime.available) return;
    ++runtime.link_epoch;
    if (state == nbt::most::kDetached || state == nbt::most::kRegistering) runtime.input.host = 0;
    runtime.failed = false;
    runtime.input.invalidate();
    runtime.visibility[0] = runtime.visibility[1] = -1;
    runtime.pending.used = 0;
}

void shiftDiagnostics(ShiftRuntime& runtime, uint32_t now_ms)
{
    SelectorEvent events[ShiftInput::event_capacity];
    unsigned count, dropped;
    SpeedStats* past = NULL;
    {
        ShiftLock lock(runtime);
        ShiftInput& input = runtime.input;
        count = input.queued;
        dropped = input.dropped;
        for (unsigned i = 0; i < count; ++i) events[i] = input.events[(input.head + i) % input.event_capacity];
        input.head = (input.head + count) % input.event_capacity;
        input.queued = input.dropped = 0;
        if (now_ms - input.stats[input.window].start_ms >= minute_ms) {
            past = &input.stats[input.window];
            input.window ^= 1;
            input.stats[input.window].start_ms = now_ms;
        }
    }
    for (unsigned i = 0; i < count; ++i) {
        const SelectorEvent& event = events[i];
        if (event.value < 0x100) printf("[shift] +%u ms %03X=%02X\n", event.at_ms, event.function, event.value);
        else printf("[shift] +%u ms %03X invalid length\n", event.at_ms, event.function);
    }
    if (dropped) printf("[shift] selector events dropped=%u\n", dropped);
    if (past) {
        past->log();
        memset(past, 0, sizeof *past);
    }
}

} // namespace
