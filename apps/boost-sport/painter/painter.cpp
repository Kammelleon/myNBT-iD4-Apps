// SPDX-License-Identifier: GPL-3.0-only
// the panel process coalesces changes and never opens a graphics window
#include "apps/boost-sport/exchange/exchange.h"
#include "apps/boost-sport/panel/panel.h"
#include "apps/boost-sport/painter/scales.hpp"
#include <signal.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

static uint64_t now_ms() {
    timespec t;
    if (clock_gettime(CLOCK_MONOTONIC, &t)) return 0;
    return uint64_t(t.tv_sec) * 1000 + t.tv_nsec / 1000000;
}

static bool current(Request& r, unsigned owner) {
    const int fd = open_record(RAM3_SPORT_INPUT);
    if (fd < 0) return false;
    const bool read_ok = read(fd, &r, sizeof r) == sizeof r;
    close(fd);
    return read_ok && r.owner == owner && r.generation && !(r.data.valid & ~SPORT_ALL)
        && recent(now_ms(), r.stamp, 900);
}

static void configure() {
    const int fd = open(SPORT_HOME "/scales.cfg", O_RDONLY | O_NONBLOCK);
    unsigned rpm = 0, nm = 0;
    if (fd >= 0) {
        char text[33];
        struct stat st;
        const ssize_t n = fstat(fd, &st) == 0 && S_ISREG(st.st_mode) ? read(fd, text, sizeof text) : -1;
        close(fd);
        if (n > 0 && n == st.st_size && sport_config::parse(text, size_t(n), rpm, nm) && sport_scales(rpm, nm)) {
            fprintf(stderr, "scales %u rpm %u Nm\n", rpm, nm);
            return;
        }
    }
    fprintf(stderr, "invalid or absent scales.cfg, using 8000 rpm 600 Nm\n");
}

int main(int argc, char** argv) {
    const int owner = argc == 2 ? atoi(argv[1]) : 0;
    if (owner <= 1) return 2;
    configure();
    static unsigned char png[max_bytes];
    Response result = Response();
    SportData last = SportData();
    Request r;
    unsigned idle = 0;
    while (kill(owner, 0) == 0) {
        if (!current(r, unsigned(owner))) {
            if (++idle >= 16) break;
            usleep(65000);
            continue;
        }
        idle = 0;
        const bool changed = result.generation != r.generation || memcmp(&last, &r.data, sizeof last);
        if (changed) {
            const int size = sport_png(&r.data, png, sizeof png);
            if (size <= 0 || size > max_bytes) return 3;
            result.owner = owner;
            result.generation = r.generation;
            result.bytes = size;
            result.checksum = digest(png, size);
            ++result.sequence;
            last = r.data;
        }
        if (changed || !recent(now_ms(), result.stamp, 550)) {
            result.stamp = r.stamp;
            if (!publish(RAM3_SPORT_FRAME, RAM3_SPORT_FRAME ".new", &result, sizeof result, png, result.bytes))
                return 4;
        }
        usleep(65000);
    }
    return 0;
}
