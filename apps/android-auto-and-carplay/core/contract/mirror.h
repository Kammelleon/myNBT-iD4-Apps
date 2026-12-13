/* SPDX-License-Identifier: GPL-3.0-only */
/* short-lived permission shared by the HMI, supervisor and video processes */
#ifndef MIRROR_CONTRACT_H
#define MIRROR_CONTRACT_H
#include <stdio.h>
#include <time.h>
#include <unistd.h>
#include "apps/android-auto-and-carplay/core/contract/ram3_screen.h"
#include "apps/android-auto-and-carplay/core/contract/ram3_package.h"

#define MIRROR_INTENT RAM3_RUNTIME "/mirror.intent"
#define MIRROR_KEY RAM3_SLOT "/mirror.key"
#define MIRROR_LEASE RAM3_RUNTIME "/mirror.lease"
#define MIRROR_STOP RAM3_RUNTIME "/mirror.stop"
#define MIRROR_PIN RAM3_RUNTIME "/mirror.pin"
#define MIRROR_IDLE RAM3_RUNTIME "/mirror.idle"
#define MIRROR_BOARD RAM3_RUNTIME "/mirror.board"
#define MIRROR_HW RAM3_RUNTIME "/decoder.hw"
#define MIRROR_FAILED RAM3_RUNTIME "/decoder.hwfail"
#define MIRROR_REBOOT RAM3_RUNTIME "/reboot.required"

static inline void mirror_mark(const char* path)
{
    FILE* f = fopen(path, "w");
    if (f)
        fclose(f);
}

static inline long long mirror_clock(void)
{
    struct timespec t;
    if (clock_gettime(CLOCK_MONOTONIC, &t))
        return -1;
    return (long long)t.tv_sec * 1000 + t.tv_nsec / 1000000;
}

static inline unsigned mirror_allowed(void)
{
    FILE* f = fopen(MIRROR_LEASE, "r");
    long long then = -1;
    unsigned id = 0;
    if (!f)
        return 0;
    int ok = fscanf(f, "%u %lld", &id, &then) == 2;
    fclose(f);
    const long long now = mirror_clock();
    if (!ok || !id || then <= 0 || now < then || now - then > 450)
        return 0;
    if (!access(RAM3_HIDDEN, F_OK) || !access(RAM3_LEAVE, F_OK) || !access(MIRROR_STOP, F_OK))
        return 0;
    if (access(MIRROR_HW, F_OK) || !access(MIRROR_FAILED, F_OK) || !access(MIRROR_REBOOT, F_OK))
        return 0;
    return id;
}
#endif
