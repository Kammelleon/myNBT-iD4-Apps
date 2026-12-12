// SPDX-License-Identifier: GPL-3.0-only
// render driving scenarios and exercise a dense trace with filled results
#include "apps/boost-sport/screens/acceleration/acceleration.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

enum { CAPACITY = 128 * 1024 };

typedef struct {
    unsigned ms, kmh;
} Knot;

static void emit(const AccelerationState *state, const char *name)
{
    unsigned char png[CAPACITY], again[CAPACITY];
    FILE *file;
    int bytes = acceleration_png(state, png, sizeof png);
    assert(bytes > 57 && bytes < CAPACITY);
    assert(!acceleration_png(state, png, 57));
    assert(!acceleration_png(state, again, bytes - 1));
    assert(acceleration_png(state, again, bytes) == bytes && !memcmp(png, again, bytes));
    file = fopen(name, "wb");
    assert(file && fwrite(png, 1, bytes, file) == (size_t)bytes);
    assert(!fclose(file));
}

static void drive(AccelerationState *state, uint64_t base_ms, const Knot *knots, unsigned n, unsigned end_ms)
{
    static const unsigned steps_ms[] = {193, 224, 172, 210, 183};
    unsigned ms = 0, i = 1, step = 0;
    while (ms <= end_ms) {
        unsigned value, span_ms;
        while (i + 1 < n && ms > knots[i].ms)
            ++i;
        span_ms = knots[i].ms - knots[i - 1].ms;
        value = knots[i - 1].kmh +
            ((knots[i].kmh - knots[i - 1].kmh) * (ms - knots[i - 1].ms) + span_ms / 2) / span_ms;
        acceleration_sample(state, base_ms + ms, value, 1);
        ms += steps_ms[step++ % (sizeof steps_ms / sizeof steps_ms[0])];
    }
}

static void preview(void)
{
    static const Knot baseline[] = {
        {0, 0}, {1250, 0}, {2100, 20}, {3100, 45}, {4200, 67}, {5300, 87}, {6250, 102},
        {8000, 121}, {10200, 141}, {13000, 162}, {16200, 181}, {19700, 201}, {20300, 204},
    };
    static const Knot rolling[] = {
        {0, 94}, {720, 104}, {2200, 124}, {3500, 139}, {5200, 157}, {6800, 172},
        {8500, 186}, {10500, 201}, {11200, 205},
    };
    AccelerationState state = {.seen = 0}, launching;
    unsigned i;
    drive(&state, 0, baseline, sizeof baseline / sizeof baseline[0], 20300);
    for (i = 0; i < ACC_INTERVALS; ++i)
        assert(state.runs[i].phase == ACC_DONE && state.runs[i].best_ms);
    for (i = 0; i <= 1200; i += 200)
        acceleration_sample(&state, 21000 + i, 0, 1);
    assert(state.armed);
    emit(&state, "../boost-sport-acceleration-ready.png");
    launching = state;
    drive(&launching, 22400, baseline, sizeof baseline / sizeof baseline[0], 4150);
    assert(launching.runs[ACC_LAUNCH].phase == ACC_RUNNING);
    emit(&launching, "../boost-sport-acceleration-running.png");
    acceleration_sample(&launching, launching.sample_ms + 201, launching.kmh - 8, 1);
    assert(launching.runs[ACC_LAUNCH].reason == ACC_SLOWING);
    emit(&launching, "../boost-sport-acceleration-aborted.png");
    drive(&state, 23100, rolling, sizeof rolling / sizeof rolling[0], 11200);
    assert(state.runs[ACC_100_200].phase == ACC_DONE && state.runs[ACC_100_200].new_best);
    emit(&state, "../boost-sport-acceleration-done.png");
}

static void stress(void)
{
    AccelerationState state = {.seen = 0};
    unsigned char png[CAPACITY];
    unsigned interval, i, variant;
    char name[48];
    assert(!acceleration_png(NULL, png, sizeof png));
    assert(!acceleration_png(&state, NULL, CAPACITY));
    emit(&state, "frame-empty.png");
    state.valid = 1;
    state.kmh = 288;
    for (variant = 0; variant < 9; ++variant) {
        for (interval = 0; interval < ACC_INTERVALS; ++interval) {
            AccelerationRun *run = &state.runs[interval];
            run->last_ms = 108800;
            run->best_ms = 88800;
        }
        AccelerationRun *run = &state.runs[ACC_100_200];
        run->phase = variant == 0 ? ACC_RUNNING : variant == 8 ? ACC_DONE : ACC_ABORTED;
        run->reason = variant % 8;
        run->new_best = variant == 8;
        run->count = ACC_TRACE_POINTS;
        run->elapsed_ms = 108800;
        for (i = 0; i < run->count; ++i) {
            run->trace[i].elapsed_ms = run->elapsed_ms * i / (run->count - 1);
            run->trace[i].kmh = i % 2 ? 200 : 100;
        }
        snprintf(name, sizeof name, "frame-stress-%u.png", variant);
        emit(&state, name);
    }
}

int main(void)
{
    preview();
    stress();
    return 0;
}
