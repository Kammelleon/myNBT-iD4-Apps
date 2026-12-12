// SPDX-License-Identifier: GPL-3.0-only
// wire shift diagnostics and drawing into the cluster loop
namespace {

void badShiftSetting(const char* key)
{
    printf("[shift] ignored setting %s\n", key);
}

ShiftRuntime* startShift(bool demo)
{
    const char* path = "/var/opt/hmi/data/rw/NbtAndroidAutoRT/shift-light";
    shift::Config config;
    if (demo) config.mode = shift::Light;
    else config = shift::readConfig(path, badShiftSetting);
    if (config.mode == shift::Off) return NULL;
    ShiftRuntime& runtime = shiftRuntime();
    runtime.config = config;
    runtime.demo = demo;
    runtime.input.started_ms = runtime.input.stats[0].start_ms = nowMs();
    runtime.input.invalidate();
    return &runtime;
}

bool shiftRoutes(ShiftRuntime& runtime)
{
    if (!g_most.addLinkListener(shiftLink, &runtime)) return false;
    if (runtime.demo) return true;
    return g_most.setInfoTap(shiftRegistry, &runtime) &&
           g_most.addRoute(Vehicle, 0, EngineSpeed, nbt::most::kOpStatus, shiftRoute, &runtime) &&
           g_most.addRoute(Vehicle, 0, Gear, nbt::most::kOpStatus, shiftRoute, &runtime) &&
           g_most.addRoute(Vehicle, 0, ShiftIndicator, nbt::most::kOpStatus, shiftRoute, &runtime);
}

bool shiftDisplaySupported(ShiftRuntime& runtime, int force_cluster)
{
    runtime.supported = !g_6wa && (force_cluster == 2 || g_probeFktHasC01 || g_probeC04 == 1);
    return runtime.supported;
}

shift::Sample demoSample(const shift::Config& config, uint32_t now_ms, uint32_t elapsed_ms)
{
    const unsigned phase_ms = elapsed_ms % 8500;
    const unsigned rise_ms = phase_ms < 4000 ? phase_ms : phase_ms < 4500 ? 4000 : 8500 - phase_ms;
    const int rpm = 750 + static_cast<int>(rise_ms) * (config.cue_rpm + 300 - 750) / 4000;
    const shift::Sample sample = {rpm, 1, now_ms, 0, 0};
    return sample;
}

bool prepareTurn(ShiftTurn& turn, long long now_ms, bool phone, bool& free, unsigned& probe)
{
    ShiftRuntime& runtime = turn.runtime;
    turn.foreign_epoch = runtime.foreign_epoch;
    turn.link_epoch = runtime.link_epoch;
    if (runtime.drawn_link_epoch != turn.link_epoch || runtime.drawn_foreign_epoch != turn.foreign_epoch) {
        runtime.hud.abandon();
        runtime.stages = shift::Stages();
        runtime.reported_failure = runtime.drawn_link_epoch == turn.link_epoch && runtime.reported_failure;
        runtime.drawn_link_epoch = turn.link_epoch;
        runtime.drawn_foreign_epoch = turn.foreign_epoch;
    }
    if (phone) runtime.phone_until_ms = now_ms + shift::Pending::timeout_ms;
    const bool yielded = now_ms < runtime.foreign_until_ms || now_ms < runtime.phone_until_ms || now_ms < g_bmwUntil;
    if (runtime.pending.expire(now_ms) && !yielded) runtime.failed = true;
    if (!runtime.available || yielded) {
        runtime.hud.abandon();
        runtime.stages = shift::Stages();
        runtime.visibility[0] = runtime.visibility[1] = -1;
        return false;
    }
    if (!runtime.hud.claimed && now_ms - runtime.visibility_ms >= 1200)
        runtime.visibility[0] = runtime.visibility[1] = -1;
    free = runtime.visibility[0] == 0 && runtime.visibility[1] == 0;
    if (runtime.visibility[0] < 0 && runtime.visibility[1] <= 0) probe = shift::Parent;
    else if (runtime.visibility[0] == 0 && runtime.visibility[1] < 0) probe = shift::Row;
    return true;
}

void shiftTurn(ShiftRuntime& runtime, bool phone, bool ending)
{
    const long long now_ms = nowMs();
    if (!runtime.demo) shiftDiagnostics(runtime, now_ms);
    if (runtime.config.mode != shift::Light || !runtime.supported) return;
    shift::Sample sample;
    unsigned probe = 0;
    bool free = false, failed = false;
    ShiftTurn turn = {runtime, 0, 0, 0, 0};
    {
        ShiftLock lock(runtime);
        if (!prepareTurn(turn, now_ms, phone, free, probe)) return;
        sample = runtime.input.sample;
        turn.reset_epoch = sample.reset_epoch;
        turn.gear_epoch = sample.gear_epoch;
        failed = runtime.failed;
    }
    if (failed && !runtime.reported_failure) {
        printf("[shift] HUDTerminal command failed or timed out, output disabled until link recovery\n");
        runtime.reported_failure = true;
    }
    const uint32_t elapsed_ms = static_cast<uint32_t>(now_ms) - runtime.input.started_ms;
    if (runtime.demo) sample = demoSample(runtime.config, now_ms, elapsed_ms);
    const shift::Picture picture = ending || failed ? shift::Blank :
        shift::update(runtime.stages, runtime.config, sample, now_ms);
    if (!ending && !failed && !runtime.hud.claimed && probe &&
        shift::gearAllowsLight(sample.gear) && sample.rpm >= runtime.config.start_rpm - 600)
        sendShift(&turn, shift::query(probe), false);
    const bool cue_visible = runtime.hud.row_up && runtime.hud.parent_up && (runtime.hud.items & 8);
    runtime.hud.render(picture, free, sendShift, &turn);
    if (!cue_visible && picture == shift::Cue && runtime.hud.row_up && runtime.hud.parent_up && (runtime.hud.items & 8))
        runtime.stages.cue_ms = nowMs();
}

void shiftWait(ShiftRuntime& runtime, bool shown, long long end_ms)
{
    const long long wake_ms = nowMs() + 250;
    do {
        shiftTurn(runtime, shown || phoneGuidance(), false);
        if (shown || runtime.config.mode == shift::Listen || !runtime.supported) {
            usleep(250000);
            break;
        }
        usleep(25000);
    } while (!g_stop && nowMs() < wake_ms && (!end_ms || nowMs() < end_ms));
}

void shiftExit(ShiftRuntime& runtime, bool shown)
{
    if (!runtime.hud.claimed) return;
    const long long deadline_ms = nowMs() + shift::Pending::timeout_ms;
    do {
        if (shown || phoneGuidance()) return;
        if (runtime.hud.claimed) shiftTurn(runtime, false, true);
        {
            ShiftLock lock(runtime);
            if (!runtime.available || nowMs() < runtime.foreign_until_ms) return;
            if (!runtime.hud.claimed && !runtime.pending.used) return;
        }
        usleep(15000);
    } while (nowMs() < deadline_ms);
    printf("[shift] cleanup could not be confirmed\n");
}

} // namespace
