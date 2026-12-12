// SPDX-License-Identifier: GPL-3.0-only
// draw a fixed-point speed trace over the pre-rendered chart grid
#ifndef APPS_BOOST_SPORT_SCREENS_ACCELERATION_CHART_H
#define APPS_BOOST_SPORT_SCREENS_ACCELERATION_CHART_H

static void ink(int x, int y, const unsigned char *rgb, unsigned alpha)
{
    unsigned char *p = pixel(x, y);
    unsigned behind = p[3] * (255 - alpha) / 255;
    unsigned total = alpha + behind;
    unsigned i;
    if (!total)
        return;
    for (i = 0; i < 3; ++i)
        p[i] = (rgb[i] * alpha + p[i] * behind + total / 2) / total;
    p[3] = total;
}

static void line(int x, int y, int end_x, int end_y, const unsigned char *rgb)
{
    int dx = end_x - x, dy = end_y - y;
    int vertical = dy > dx || -dy > dx;
    int major = vertical ? y : x;
    int minor = vertical ? x : y;
    int length = vertical ? (dy < 0 ? -dy : dy) : dx;
    int step = vertical && dy < 0 ? -1 : 1;
    int slope = length ? 65536 * (vertical ? dx : dy) / length : 0;
    int i, offset;
    for (i = 0; i <= length; ++i) {
        int fixed = 65536 * minor + slope * i;
        int base = fixed / 65536, fraction = (fixed / 256) % 256;
        int along = major + step * i;
        int coverage[] = {(255 - fraction) / 2, 255 - fraction / 2, 128 + fraction / 2, fraction / 2};
        for (offset = -1; offset <= 2; ++offset) {
            int across = base + offset;
            ink(vertical ? across : along, vertical ? along : across, rgb, coverage[offset + 1]);
        }
    }
}

static void draw_chart(const AccelerationRun *run, const View *view)
{
    const unsigned interval = view->interval;
    static const unsigned char history_rgb[] = {117, 145, 169};
    int history = view->status == VIEW_READY && view->show_trace;
    const unsigned char *rgb = history ? history_rgb : trace_rgb[view->color];
    unsigned i, extent_ms, tick = 0;
    int x = CHART_LEFT, y = CHART_BOTTOM;
    if (view->show_trace)
        while (run->elapsed_ms > time_scales_ms[tick] && tick + 1 < sizeof time_scales_ms / sizeof *time_scales_ms)
            ++tick;
    extent_ms = time_scales_ms[tick];
    tile(&chart_title, history, CHART_LEFT - 1, 201);
    tile(&speed_ticks, interval == ACC_100_200 ? 1 : interval == ACC_80_120 ? 2 : 0,
         CHART_LEFT - 48, CHART_BOTTOM - 10);
    tile(&speed_ticks, interval == ACC_LAUNCH ? 1 : interval == ACC_100_200 ? 3 : 4,
         CHART_LEFT - 48, CHART_TOP - 10);
    tile(&time_ticks, tick, CHART_RIGHT - 50, 338);
    if (!view->show_trace)
        return;
    for (i = 0; i < run->count && i < ACC_TRACE_POINTS; ++i) {
        unsigned value = run->trace[i].kmh;
        unsigned lower = lower_kmh[interval], upper = upper_kmh[interval];
        unsigned elapsed_ms = run->trace[i].elapsed_ms;
        int nx = CHART_LEFT + (CHART_RIGHT - CHART_LEFT) * elapsed_ms / extent_ms;
        int ny;
        value = value < lower ? lower : value > upper ? upper : value;
        ny = CHART_BOTTOM - (CHART_BOTTOM - CHART_TOP) * (value - lower) / (upper - lower);
        line(x, y, nx, ny, rgb);
        x = nx;
        y = ny;
    }
    for (i = 0; i < 3; ++i) {
        ink(x - 1 + i, y - 1, rgb, 240);
        ink(x - 1 + i, y, rgb, 255);
        ink(x - 1 + i, y + 1, rgb, 240);
    }
}

#endif
