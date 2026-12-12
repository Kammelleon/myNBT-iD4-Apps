// SPDX-License-Identifier: GPL-3.0-only
// compose readings on a transparent canvas and encode one RGBA image
#include "apps/boost-sport/panel/panel.h"
#include <string.h>
#include <zlib.h>

typedef struct {
    unsigned offset, x, y, width, height, count;
} Slot;

#include "apps/boost-sport/panel/layout.h"

static unsigned char pixels[PIXEL_BYTES];
static int loaded;

static int load_art(void)
{
    uLongf bytes = sizeof pixels;
    if (!loaded) {
        int ok = uncompress(pixels, &bytes, sport_panel_art, ART_BYTES);
        loaded = ok == Z_OK && bytes == sizeof pixels;
    }
    return loaded;
}

static unsigned char *row(const Slot *slot, unsigned y)
{
    return pixels + (slot->y + y) * ROW_BYTES + 1 + 4 * slot->x;
}

#include "apps/boost-sport/panel/scales.h"

int sport_scales(unsigned rpm, unsigned nm)
{
    unsigned r, t;
    for (r = 0; r < sizeof rpm_limits / sizeof rpm_limits[0]; ++r)
        if (rpm_limits[r] == rpm)
            break;
    for (t = 0; t < sizeof nm_limits / sizeof nm_limits[0]; ++t)
        if (nm_limits[t] == nm)
            break;
    if (r >= sizeof rpm_limits / sizeof rpm_limits[0] || t >= sizeof nm_limits / sizeof nm_limits[0])
        return 0;
    rpm_index = r;
    nm_index = t;
    scale_pending = 1;
    return 1;
}

static void tile(const Slot *slot, unsigned cell, unsigned value)
{
    unsigned width_bytes = slot->width * 4;
    const unsigned char *src = pixels + slot->offset + value * slot->height * width_bytes;
    unsigned y;
    for (y = 0; y < slot->height; ++y) {
        memcpy(row(slot, y) + cell * width_bytes, src, width_bytes);
        src += width_bytes;
    }
}

static void number(const Slot *slot, int value, int valid)
{
    int sign = valid && value < 0;
    unsigned digits = sign ? -value : value;
    unsigned i;
    for (i = slot->count; i; --i) {
        unsigned glyph = 11;
        if (valid && (digits || i == slot->count)) {
            glyph = digits % 10;
            digits /= 10;
        } else if (sign || (!valid && i == slot->count)) {
            glyph = 10;
            sign = 0;
        }
        tile(slot, i - 1, glyph);
    }
}

static void bar(const Slot *slot, int value, int maximum)
{
    const unsigned char *off = pixels + slot->offset;
    unsigned width_bytes = slot->width * 4;
    const unsigned char *on = off + width_bytes * slot->height;
    unsigned y;
    for (y = 0; y < slot->height; ++y) {
        unsigned char *dst = row(slot, y);
        unsigned edge = 0;
        if (value >= maximum)
            edge = slot->width;
        else if (value > 0) {
            unsigned tilt = slot->count;
            edge = ((slot->width - tilt) * value + maximum / 2) / maximum;
            edge += tilt * (slot->height - 1 - y) / (slot->height - 1);
        }
        memcpy(dst, on, 4 * edge);
        memcpy(dst + 4 * edge, off + 4 * edge, width_bytes - 4 * edge);
        off += width_bytes;
        on += width_bytes;
    }
}

static void temperature(const Slot *slot, const Slot *track, int value, int valid)
{
    Slot digits = *slot, unit = degrees_slot;
    unsigned count = !valid ? 1 : (value < -9 || value >= 100) ? 3 : (value < 0 || value >= 10) ? 2 : 1;
    unsigned y, area = slot->width * slot->count + unit.x + unit.width;
    for (y = 0; y < slot->height; ++y)
        memset(row(slot, y), 0, area * 4);
    digits.count = count;
    digits.x += (slot->count - count) * slot->width / 2;
    unit.x += digits.x + count * digits.width;
    unit.y = digits.y;
    number(&digits, value, valid);
    tile(&unit, 0, 0);
    bar(track, value, MAX_TEMP_C);
    if (valid) {
        unsigned tip = value < 0 ? 0 : value > MAX_TEMP_C ? MAX_TEMP_C : value;
        unsigned x = ((track->width - 3) * tip + MAX_TEMP_C / 2) / MAX_TEMP_C;
        for (y = 0; y < track->height; ++y)
            memset(row(track, y) + 4 * x, 255, 12);
    }
}

static void draw(const SportData *d)
{
    int rpm = (d->valid & SPORT_RPM) && d->rpm >= 0 && d->rpm <= 9999;
    int speed = (d->valid & SPORT_KMH) && d->kmh >= 0 && d->kmh <= 999;
    int torque = (d->valid & SPORT_NM) && d->nm >= -999 && d->nm <= 9999;
    int coolant = (d->valid & SPORT_COOLANT) && d->coolant >= -40 && d->coolant <= 200;
    int oil = (d->valid & SPORT_OIL) && d->oil >= -40 && d->oil <= 200;
    number(&rpm_slot, rpm ? d->rpm : 0, rpm);
    number(&speed_slot, speed ? d->kmh : 0, speed);
    number(&torque_slot, torque ? d->nm : 0, torque);
    temperature(&coolant_slot, &coolant_bar, coolant ? d->coolant : 0, coolant);
    temperature(&oil_slot, &oil_bar, oil ? d->oil : 0, oil);
    bar(&rpm_bar, rpm ? d->rpm : 0, rpm_limits[rpm_index]);
    bar(&torque_bar, torque ? d->nm : 0, nm_limits[nm_index]);
}

#include "apps/boost-sport/panel/encode.h"

int sport_png(const SportData *data, unsigned char *png, unsigned capacity)
{
    if (!data || !png || capacity <= 57 || !load_art())
        return 0;
    draw_scales();
    draw(data);
    return encode_image(png, capacity);
}
