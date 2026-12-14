// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// pending mirror source at knob shutdown
#include <cassert>
#include "apps/android-auto-and-carplay/core/knob/knob.hpp"

static bool disabled;
static int fileStatus(const char* path, int mode);
#define access fileStatus
#include "apps/android-auto-and-carplay/runtime/knob/source_restore.cpp"
#undef access
#undef printf

nbt::DsiClient::DsiClient() {}
nbt::most::Client::Client() {}
int stamped(const char*, ...) { return 0; }
long long clock_ms() { return 1000; }

static int fileStatus(const char* path, int mode) {
    assert(mode == F_OK);
    if (!strcmp(path, MIRROR_PIN)) return 0;
    return disabled && !strcmp(path, knob::kRestoreSourceOff) ? 0 : -1;
}

namespace knob {
unsigned g_auxSource = 0xf3;
int g_lastSource;
long long g_ourSourceRequestMs;
int g_sourceBeforeOurSwitch;
const char* const kVoice = "voice";
static int cleared, requested;
bool sessionRunning() { return true; }
int mediaState() { return 2; }
void clearOutWant() { ++cleared; }
bool requestSource(nbt::most::Client&, unsigned source) {
    requested = source;
    return true;
}
unsigned connectionCmd(nbt::most::Client&, unsigned command, unsigned source) {
    assert(command == 0x054 && source == g_auxSource);
    requested = -2;
    return 1;
}

static void check(int original, int current, int expected) {
    nbt::most::Client most;
    g_prevMedia = 3;
    g_mediaNextCheck = cleared = requested = 0;
    g_lastSource = original;
    playSwitchIfNeeded(most);
    assert(requested == (int)g_auxSource);
    g_lastSource = current;
    requested = 0;
    restoreMirrorSource(most);
    assert(cleared == 1 && requested == expected);
    restoreMirrorSource(most);
    assert(cleared == 1);
}
}

int main() {
    knob::check(0x10, 0xf3, 0x10);
    knob::check(-2, 0xf3, -2);
    knob::check(0x10, 0x11, 0);
    disabled = true;
    knob::check(0x10, 0xf3, 0);
}
