// SPDX-License-Identifier: GPL-3.0-only
// clip a slanted segmented fill to the reading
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
