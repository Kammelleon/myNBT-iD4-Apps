// SPDX-License-Identifier: GPL-3.0-only
// region speed-lock exemption (AU, HK, TW) via CSpecialAppsHelper::getPreventSpeedLock
#ifndef PLATFORM_IDRIVE_SPEED_LOCK_HPP
#define PLATFORM_IDRIVE_SPEED_LOCK_HPP

#ifdef __QNXNTO__
#include "platform/idrive/proc_scan.hpp"
#include <setjmp.h>
#include <signal.h>
#include <stdlib.h>
#include <string.h>

namespace speed_lock {
struct State {
    unsigned long vt_new[2 + 32];
    unsigned long obj, vt_prev, orig_fn;
    char app_name[64];
    size_t app_len;
    sigjmp_buf jmp;
};

inline State& state() { static State s; return s; }
inline void segv_guard(int) { siglongjmp(state().jmp, 1); }

inline bool match_hmi_string(unsigned long s, const char* name, size_t len) {
    if (!s || !len || *(unsigned int*)(s + 20) != len) return false;
    const unsigned short* text = (const unsigned short*)(unsigned long)*(unsigned int*)(s + 4);
    if (!text) return false;
    for (size_t i = 0; i < len; ++i)
        if (text[i] != (unsigned short)(unsigned char)name[i]) return false;
    return true;
}

inline bool hook_fn(unsigned long self, unsigned long app) {
    static const char aacp[] = "NbtAndroidAuto";
    State& st = state();
    const unsigned long s = app
        ? ((unsigned long (*)(unsigned long))(unsigned long)(*(unsigned int*)(*(unsigned int*)app + 12)))(app) : 0;
    if (match_hmi_string(s, st.app_name, st.app_len) || match_hmi_string(s, aacp, sizeof(aacp) - 1)) return true;
    return ((bool (*)(unsigned long, unsigned long))st.orig_fn)(self, app);
}

inline int find_slot(const proc_scan::Map* maps, int n, const unsigned long* vt_copy, int cnt) {
    for (int i = 0; i < cnt; ++i)
        for (int k = 0; k < 24; ++k) {
            const unsigned char* c = (const unsigned char*)vt_copy[2 + i] + k;
            const unsigned long str = *(unsigned int*)(c + 1);
            if (*c == 0x68 && proc_scan::in_rodata(maps, n, str) &&
                strcmp((const char*)str, "getPreventSpeedLock") == 0) return i;
        }
    return -1;
}

inline unsigned long find_object(const proc_scan::Map* maps, int n, unsigned long vt,
                                 unsigned long ti, int slot, unsigned long* cur_vt_out) {
    for (int m = 0; m < n; ++m) {
        if (!maps[m].w || maps[m].start < vt) continue;
        for (unsigned long p = (unsigned long)maps[m].start; p + 8 <= maps[m].end; p += 4) {
            const unsigned long w = *(volatile unsigned int*)p;
            if (w == vt && proc_scan::in_maps(maps, n, *(volatile unsigned int*)(p + 4), 0)) {
                *cur_vt_out = w;
                return p;
            }
            if (ti && w >= 0x10000UL && (w & 3UL) == 0 &&
                proc_scan::in_maps(maps, n, w - 8, 0) &&
                proc_scan::in_maps(maps, n, w + (unsigned long)slot * 4, 0) &&
                *(unsigned int*)(w - 8) == 0 && *(unsigned int*)(w - 4) == (unsigned int)ti &&
                proc_scan::in_maps(maps, n, *(volatile unsigned int*)(p + 4), 0)) {
                // chain onto an already-hooked CSpecialAppsHelper vtable from another plugin
                *cur_vt_out = w;
                return p;
            }
        }
    }
    return 0;
}

inline bool install_once() {
    State& st = state();
    if (st.obj) return true;
    proc_scan::Map* maps = (proc_scan::Map*)malloc(1024 * sizeof(*maps));
    if (!maps) return true;
    volatile bool done = false;
    struct sigaction sa, old;
    memset(&sa, 0, sizeof(sa));
    sa.sa_handler = segv_guard;
    sigaction(SIGSEGV, &sa, &old);
    if (sigsetjmp(st.jmp, 1) == 0) {
        const int n = proc_scan::read_maps(maps, 1024);
        unsigned long ti = 0;
        const unsigned long name = proc_scan::find_string(maps, n, "18CSpecialAppsHelper");
        const unsigned long vt = name ? proc_scan::vtable_by_rtti(maps, n, name, &ti) : 0;
        unsigned long tmp_vt[2 + 32];
        const int orig_cnt = vt ? proc_scan::copy_vtable(maps, n, vt, tmp_vt, 32) : 0;
        const int slot = find_slot(maps, n, tmp_vt, orig_cnt);
        unsigned long cur_vt = 0;
        const unsigned long obj = (slot >= 0) ? find_object(maps, n, vt, ti, slot, &cur_vt) : 0;
        if (obj && cur_vt && proc_scan::copy_vtable(maps, n, cur_vt, st.vt_new, 32) > slot) {
            st.obj = obj;
            st.vt_prev = cur_vt;
            st.orig_fn = st.vt_new[2 + slot];
            st.vt_new[2 + slot] = (unsigned long)&hook_fn;
            *(volatile unsigned int*)obj = (unsigned int)(unsigned long)&st.vt_new[2];
        }
        done = true;
    }
    sigaction(SIGSEGV, &old, 0);
    free(maps);
    return done;
}

// must run before bmw::PluginApp is constructed: iDrive queries getPreventSpeedLock once at registration
inline void exempt(const char* name) {
    if (!name || !*name) return;
    State& st = state();
    const size_t len = strlen(name);
    if (len >= sizeof(st.app_name)) return;
    memcpy(st.app_name, name, len + 1);
    st.app_len = len;
    for (int i = 0; i < 3 && !install_once(); ++i) {}
}

inline void restore() {
    State& st = state();
    if (!st.obj || !st.vt_prev) return;
    struct sigaction sa, old;
    memset(&sa, 0, sizeof(sa));
    sa.sa_handler = segv_guard;
    sigaction(SIGSEGV, &sa, &old);
    if (sigsetjmp(st.jmp, 1) == 0) {
        if (*(volatile unsigned int*)st.obj == (unsigned int)(unsigned long)&st.vt_new[2])
            *(volatile unsigned int*)st.obj = (unsigned int)st.vt_prev;
    }
    sigaction(SIGSEGV, &old, 0);
    st.obj = st.vt_prev = st.orig_fn = 0;
}
}
#else
namespace speed_lock {
inline void exempt(const char*) {}
inline void restore() {}
}
#endif
#endif
