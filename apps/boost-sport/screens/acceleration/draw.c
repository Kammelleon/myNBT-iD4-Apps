// SPDX-License-Identifier: GPL-3.0-only
// compose acceleration readings and encode them with the Sport PNG encoder
#include "apps/boost-sport/screens/acceleration/intervals.h"
#include "apps/boost-sport/screens/acceleration/view.h"
#include <string.h>
#include <zlib.h>

typedef struct { unsigned offset, width, height; } Tile;

#include "apps/boost-sport/screens/acceleration/acceleration_art.h"

static unsigned char artwork[ATLAS_BYTES], pixels[IMAGE_BYTES];
static int loaded;

static unsigned char *pixel(unsigned x, unsigned y)
{
    return pixels + y * ROW_BYTES + 1 + 4 * x;
}

static void tile(const Tile *tile, unsigned glyph, unsigned x, unsigned y)
{
    unsigned row, bytes = tile->width * 4;
    const unsigned char *src = artwork + tile->offset + glyph * tile->height * bytes;
    for (row = 0; row < tile->height; ++row)
        memcpy(pixel(x, y + row), src + row * bytes, bytes);
}

static unsigned digits(unsigned value)
{
    return value < 10 ? 1 : value < 100 ? 2 : 3;
}

static void integer(const Tile *font, unsigned x, unsigned y, unsigned value)
{
    unsigned left = digits(value);
    do {
        tile(font, value % 10, x + --left * font->width, y);
        value /= 10;
    } while (left);
}

static unsigned time_value(const Tile *font, const Tile *dot, unsigned edge, unsigned y,
                           unsigned elapsed_ms, int valid, int right)
{
    unsigned tenths = (elapsed_ms + 50) / 100;
    unsigned whole = tenths / 10;
    unsigned size = valid ? (digits(whole) + 1) * font->width + dot->width : font->width;
    unsigned x = right ? edge - size : edge;
    if (valid) {
        integer(font, x, y, whole);
        x += digits(whole) * font->width;
        tile(dot, 0, x, y);
        tile(font, tenths % 10, x + dot->width, y);
    } else {
        tile(font, 10, x, y);
    }
    return size;
}

static void progress(const AccelerationRun *run, const View *view)
{
    unsigned lower = lower_kmh[view->interval], upper = upper_kmh[view->interval];
    unsigned count = 0, y, bytes = track.width * 4;
    const unsigned char *off = artwork + track.offset;
    const unsigned char *on = off + (1 + view->color) * track.height * bytes;
    if (view->show_trace && view->status != VIEW_READY && run->count) {
        unsigned kmh = run->trace[run->count - 1].kmh;
        if (kmh >= upper)
            count = BAR_COUNT;
        else if (kmh > lower)
            count = BAR_COUNT * (kmh - lower) / (upper - lower);
    }
    for (y = 0; y < track.height; ++y) {
        unsigned edge = count * (track.width - BAR_TILT) / BAR_COUNT;
        unsigned char *dst = pixel(22, 177 + y);
        if (count)
            edge += BAR_TILT * (track.height - 1 - y) / (track.height - 1);
        memcpy(dst, on + y * bytes, edge * 4);
        memcpy(dst + edge * 4, off + y * bytes + edge * 4, bytes - edge * 4);
    }
}

#include "apps/boost-sport/screens/acceleration/chart.h"

static void draw(const AccelerationState *state)
{
    static const unsigned result_y[ACC_INTERVALS] = {89, 177, 266};
    View view = select_view(state);
    const AccelerationRun *run = &state->runs[view.interval];
    unsigned i, width;
    int timed = view.status == VIEW_RUNNING || view.status == VIEW_DONE;
    tile(&titles, view.detail == VIEW_ROLLING ? ACC_INTERVALS : view.interval, 25, 12);
    width = time_value(&timer, &timer_dot, 22, 51, run->elapsed_ms, timed, 0);
    if (timed)
        tile(&seconds, 0, 27 + width, 87);
    if (state->valid)
        integer(&speed, 538 - digits(state->kmh) * speed.width, 78, state->kmh);
    else
        tile(&speed, 10, 538 - speed.width, 78);
    tile(&statuses, view.status, 25, 135);
    if (view.detail != VIEW_NO_DETAIL)
        tile(&details, view.detail, 136, 135);
    for (i = 0; i < ACC_INTERVALS; ++i) {
        const AccelerationRun *entry = &state->runs[i];
        time_value(&result, &result_dot, 886, result_y[i], entry->last_ms, entry->last_ms != 0, 1);
        time_value(&result, &result_dot, 1006, result_y[i], entry->best_ms, entry->best_ms != 0, 1);
    }
    progress(run, &view);
    draw_chart(run, &view);
}

#include "apps/boost-sport/screens/acceleration/encode.h"

int acceleration_png(const AccelerationState *state, unsigned char *png, unsigned capacity)
{
    if (!state || !png || capacity <= 57)
        return 0;
    if (!loaded) {
        uLongf bytes = sizeof artwork;
        loaded = uncompress(artwork, &bytes, acceleration_art, ART_BYTES) == Z_OK && bytes == sizeof artwork;
        if (!loaded)
            return 0;
    }
    memcpy(pixels, artwork, IMAGE_BYTES);
    draw(state);
    return encode_image(png, capacity);
}
