// SPDX-License-Identifier: GPL-3.0-only
// composite pre-rasterized glyphs and bars onto a transparent canvas
#include "apps/engine-temperatures/painter/painter.hpp"
#include "platform/picture/picture.hpp"
#include <string.h>
#include <zlib.h>

namespace temperatures {
namespace {
struct Slot {
    unsigned offset, x, y, width, height, count;
};
#include "apps/engine-temperatures/painter/layout.hpp"

enum { row_bytes = 4 * panel_width + 1, IMAGE_BYTES = row_bytes * panel_height };
unsigned char pixels[IMAGE_BYTES + art_pixels];

bool loadArt() {
    static bool loaded;
    if (!loaded) {
        uLongf bytes = art_pixels;
        loaded = uncompress(pixels + IMAGE_BYTES, &bytes, temperature_art, sizeof temperature_art) == Z_OK
            && bytes == art_pixels;
    }
    return loaded;
}

unsigned char* row(const Slot* slot, unsigned y) {
    return pixels + (slot->y + y) * row_bytes + 1 + slot->x * 4;
}

#include "platform/picture/bar/bar.h"
#include "platform/picture/encode/encode.h"

void tile(const Slot& slot, unsigned index = 0) {
    const unsigned stride = slot.width * 4;
    const unsigned char* src = pixels + IMAGE_BYTES + slot.offset + index * slot.height * stride;
    for (unsigned y = 0; y < slot.height; ++y) {
        unsigned char* dst = row(&slot, y);
        for (unsigned x = 0; x < stride; x += 4) {
            if (src[x + 3]) memcpy(dst + x, src + x, 4);
        }
        src += stride;
    }
}

void number(int value_c, unsigned y) {
    char value[8] = "-";
    if (value_c != missing) snprintf(value, sizeof value, "%d", value_c);
    Slot digit = digits, unit = degrees;
    digit.x += digit.width * (digit.count - strlen(value));
    digit.y += y;
    for (const char* c = value; *c; ++c) {
        tile(digit, *c == '-' ? 10 : *c - '0');
        digit.x += digit.width;
    }
    unit.y += y;
    if (value_c != missing) tile(unit);
}

void text(const char* line, unsigned x, unsigned y) {
    Slot letter = letters;
    letter.x = x;
    letter.y = y;
    for (; *line && letter.x + letter.width <= panel_width; ++line) {
        const unsigned glyph = static_cast<unsigned char>(*line) - 32u;
        if (glyph >= sizeof advances) continue;
        tile(letter, glyph);
        letter.x += advances[glyph];
    }
}

void warmup(const Row& status, unsigned y) {
    const char* const states[] = {"-", "Cold", "Warming", "Ready"};
    text(states[status.state], 44, y);
    const int rate = status.trend_tenths_per_min;
    char line[48];
    if (rate) {
        const int magnitude = rate < 0 ? -rate : rate;
        snprintf(line, sizeof line, "%c%d.%d \x7f" "C/min", rate < 0 ? '-' : '+', magnitude / 10, magnitude % 10);
        text(line, 182, y);
    }
    if (status.eta_min == under_minute) text("under 1 min", 342, y);
    else if (status.eta_min != no_eta) {
        snprintf(line, sizeof line, "ready in about %d min", status.eta_min);
        text(line, 342, y);
    }
}

void gauge(const Gauge& g, unsigned index) {
    const Slot* const titles[] = {&coolant, &engine_oil, &transmission};
    const int hot_c[] = {117, 140, 140};
    const unsigned y = index * row_step;
    Slot title = *titles[index], scale = ticks;
    Slot track = g.value_c < 80 ? blue : g.value_c < hot_c[index] ? amber : red;
    title.y += y;
    scale.y += y;
    track.y += y;
    track.offset += IMAGE_BYTES;
    tile(title);
    number(g.value_c, y);
    bar(&track, g.value_c, 160);
    tile(scale);
    warmup(g.warmup, y + 83);
}

void timer(const Panel& panel) {
    if (panel.timer == hidden) return;
    char line[54];
    snprintf(line, sizeof line, "%s %llu:%02u",
             panel.timer == running ? "Engine running" : "Warm after",
             static_cast<unsigned long long>(panel.elapsed_s / 60), unsigned(panel.elapsed_s % 60));
    text(line, 44, 342);
}
}

int drawPanel(const Panel& panel, unsigned char* png, unsigned capacity) {
    if (!png || capacity <= 57 || !loadArt()) return 0;
    memset(pixels, 0, IMAGE_BYTES);
    for (unsigned i = 0; i < temperature_rows; ++i) {
        if (i < 2 || panel.gauges[i].value_c != missing) gauge(panel.gauges[i], i);
    }
    timer(panel);
    return encode_image(png, capacity);
}
}
