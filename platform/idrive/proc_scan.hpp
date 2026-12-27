// SPDX-License-Identifier: GPL-3.0-only
// read-only QNX process memory map scan for RTTI vtable lookup
#ifndef PLATFORM_IDRIVE_PROC_SCAN_HPP
#define PLATFORM_IDRIVE_PROC_SCAN_HPP

#ifdef __QNXNTO__
#include <devctl.h>
#include <errno.h>
#include <fcntl.h>
#include <stdint.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/procfs.h>
#include <unistd.h>

namespace proc_scan {
struct Map { unsigned long long start, end; int x, w; };

inline int read_maps(Map* out, int omax) {
    static procfs_mapinfo info[2048];
    const int as = open("/proc/self/as", O_RDONLY);
    if (as < 0) return 0;
    int total = 0;
    if (devctl(as, DCMD_PROC_MAPINFO, 0, 0, &total) != EOK || total <= 0) { close(as); return 0; }
    if (total > 2048) total = 2048;
    int got = 0;
    if (devctl(as, DCMD_PROC_MAPINFO, info, total * sizeof(info[0]), &got) != EOK) { close(as); return 0; }
    close(as);
    if (got > total) got = total;
    int count = 0;
    for (int i = 0; i < got && count < omax; ++i) {
        if (info[i].vaddr >= 0xc0000000ULL || !(info[i].flags & PROT_READ)) continue;
        out[count].start = info[i].vaddr;
        out[count].end = info[i].vaddr + info[i].size;
        out[count].x = (info[i].flags & PROT_EXEC) ? 1 : 0;
        out[count].w = (info[i].flags & PROT_WRITE) ? 1 : 0;
        ++count;
    }
    return count;
}

inline int in_maps(const Map* m, int n, unsigned long addr, int need_exec) {
    for (int i = 0; i < n; ++i)
        if (addr >= m[i].start && addr < m[i].end && (!need_exec || m[i].x)) return 1;
    return 0;
}

inline int in_rodata(const Map* m, int n, unsigned long addr) {
    for (int i = 0; i < n; ++i)
        if (addr >= m[i].start && addr < m[i].end) return !m[i].w;
    return 0;
}

inline const unsigned char* find_bytes(const unsigned char* s, const unsigned char* e,
                                       const unsigned char* pat, size_t len) {
    if (!len || s + len > e) return 0;
    const unsigned char* p = s;
    while (p + len <= e) {
        const unsigned char* hit = (const unsigned char*)memchr(p, pat[0], (size_t)(e - len - p + 1));
        if (!hit) return 0;
        if (len == 1 || memcmp(hit + 1, pat + 1, len - 1) == 0) return hit;
        p = hit + 1;
    }
    return 0;
}

inline unsigned long find_string(const Map* m, int n, const char* s) {
    static const unsigned long long tail_bytes = 8ULL * 1024 * 1024;
    const size_t len = strlen(s) + 1;
    const unsigned char* pat = (const unsigned char*)s;
    for (int pass = 0; pass < 2; ++pass) {
        for (int i = 0; i < n; ++i) {
            if (m[i].w || ((pass == 0) != (m[i].start < 0x10000000ULL))) continue;
            const unsigned long long tail = (m[i].end - m[i].start > tail_bytes) ? (m[i].end - tail_bytes) : m[i].start;
            for (int half = 0; half < 2; ++half) {
                const unsigned long long rs = (half == 0) ? tail : m[i].start;
                const unsigned long long re = (half == 0) ? m[i].end : tail;
                if (rs >= re) continue;
                const unsigned char* hit = find_bytes((const unsigned char*)(unsigned long)rs,
                                                      (const unsigned char*)(unsigned long)re, pat, len);
                if (hit) return (unsigned long)hit;
            }
        }
    }
    return 0;
}

inline unsigned long vtable_for_ti(const Map* m, int n, unsigned long ti, int prefer_idx) {
    const unsigned int want = (unsigned int)ti;
    for (int pass = 0; pass < 2; ++pass) {
        for (int i = 0; i < n; ++i) {
            if (m[i].w || ((pass == 0) != (i == prefer_idx))) continue;
            const unsigned int* p = (const unsigned int*)(unsigned long)((m[i].start + 3ULL) & ~3ULL);
            const unsigned int* e = (const unsigned int*)(unsigned long)(m[i].end & ~3ULL);
            for (const unsigned int* q = p + 1; q + 1 < e; ++q)
                if (*q == want && *(q - 1) == 0 && in_maps(m, n, *(q + 1), 1)) return (unsigned long)(q + 1);
        }
    }
    return 0;
}

inline unsigned long vtable_by_rtti(const Map* m, int n, unsigned long name_addr, unsigned long* ti_out) {
    static const unsigned long long tail_bytes = 8ULL * 1024 * 1024;
    const unsigned int want = (unsigned int)name_addr;
    for (int pass = 0; pass < 2; ++pass) {
        for (int i = 0; i < n; ++i) {
            if (m[i].w || ((pass == 0) != (m[i].start < 0x10000000ULL))) continue;
            const unsigned long long tail = (m[i].end - m[i].start > tail_bytes) ? (m[i].end - tail_bytes) : m[i].start;
            for (int half = 0; half < 2; ++half) {
                const unsigned long long rs = (half == 0) ? tail : m[i].start;
                const unsigned long long re = (half == 0) ? m[i].end : tail;
                if (rs >= re) continue;
                const unsigned int* p = (const unsigned int*)(unsigned long)((rs + 3ULL) & ~3ULL);
                const unsigned int* e = (const unsigned int*)(unsigned long)(re & ~3ULL);
                for (; p < e; ++p) {
                    if (*p != want) continue;
                    const unsigned long ti = (unsigned long)p - 4;
                    const unsigned long vt = vtable_for_ti(m, n, ti, i);
                    if (vt) { if (ti_out) *ti_out = ti; return vt; }
                }
            }
        }
    }
    return 0;
}

inline int copy_vtable(const Map* m, int n, unsigned long src_vt, unsigned long* dst, int max_slots) {
    if (!in_maps(m, n, src_vt - 8, 0) || !in_maps(m, n, src_vt, 0)) return 0;
    dst[0] = *(unsigned int*)(src_vt - 8);
    dst[1] = *(unsigned int*)(src_vt - 4);
    int cnt = 0;
    for (; cnt < max_slots; ++cnt) {
        if (!in_maps(m, n, src_vt + (unsigned long)cnt * 4, 0)) break;
        const unsigned long fn = *(unsigned int*)(src_vt + (unsigned long)cnt * 4);
        if (!fn || !in_maps(m, n, fn, 1)) break;
        dst[2 + cnt] = fn;
    }
    return cnt;
}
}
#endif
#endif
