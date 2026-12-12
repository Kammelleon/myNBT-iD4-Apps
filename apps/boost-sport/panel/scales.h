// SPDX-License-Identifier: GPL-3.0-only
// update the two scale captions when the configured range changes
static unsigned rpm_index = RPM_DEFAULT_INDEX;
static unsigned nm_index = NM_DEFAULT_INDEX;
static int scale_pending = 1;

static void caption(const Slot *slot, unsigned index)
{
    const unsigned char *src = pixels + slot->offset + index * slot->width * slot->height;
    unsigned x, y;
    for (y = 0; y < slot->height; ++y) {
        unsigned char *dst = row(slot, y);
        memset(dst, 0, 4 * slot->width);
        for (x = 0; x < slot->width; ++x) {
            unsigned char alpha = *src++;
            if (alpha) {
                memcpy(dst + 4 * x, scale_rgb, 3);
                dst[4 * x + 3] = alpha;
            }
        }
    }
}

static void draw_scales(void)
{
    if (scale_pending) {
        caption(&rpm_scale, rpm_index);
        caption(&nm_scale, nm_index);
        scale_pending = 0;
    }
}
