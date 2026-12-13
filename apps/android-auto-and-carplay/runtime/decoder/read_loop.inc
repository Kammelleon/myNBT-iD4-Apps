/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Valentin Radu. GNU GPL version 3 with the additional permission in NOTICE.md (GPLv3 parts). */

/* part of nbt_decoder.c's single translation unit: reading the FIFO and the run loop */

static int read_source(size_t* fill)
{
    if (memcmp(g_input, "MIR1", 4))
        return 1;
    unsigned id;
    memcpy(&id, g_input + 4, sizeof(id));
    if (!id || !g_opt.hw || g_opt.width != 1280 || g_opt.height != 480 || shown_rows(480) != 480 ||
        mirror_allowed() != id)
        return 0;
    mirror_session = id;
    *fill -= 8;
    memmove(g_input, g_input + 8, *fill);
    decoder_say("mirror: starting hardware session %u", id);
    return 1;
}

/* one writer, until it closes the FIFO (0) or the program is told to stop (-1) */
static int read_session(int fd)
{
    size_t fill = 0, scan = 0;
    long start = -1;   /* the NAL unit being read */
    int initial = !g_opt.bench;
    feed_reset();
    while (!g_quit) {
        if (!g_opt.bench) {
            window_policy();
            if (!mirror_visible())
                return 0;
            fd_set in;
            FD_ZERO(&in);
            FD_SET(fd, &in);
            /* 20 ms: reverse has to be seen quickly (camera_coming) */
            struct timeval wait = {0, 20000};
            if (select(fd + 1, &in, 0, 0, &wait) <= 0)
                continue;
        }
        stats_maybe();
        if (fill == INPUT_SIZE) {
            decoder_say("input: no start code in %d bytes, starting over", INPUT_SIZE);
            fill = scan = 0;
            start = -1;
        }
        const ssize_t n = read(fd, g_input + fill, INPUT_SIZE - fill);
        if (n == 0) {
            if (!mirror_session)
                feed_end(fill, start);
            return 0;
        }
        if (n < 0 && errno == EINTR)
            continue;
        if (n < 0)
            return 0;
        fill += (size_t)n;
        if (initial && fill < 8)
            continue;
        if (initial && !read_source(&fill))
            return 0;
        initial = 0;
        start = feed_scan(fill, scan, start);
        if (start > 0) {
            memmove(g_input, g_input + start, fill - (size_t)start);
            fill -= (size_t)start;
            start = 0;
        }
        scan = fill > 3 ? fill - 3 : 1;
    }
    return -1;
}

static void session_close(void)
{
    const int ui = ui_lock();
    g_win.shown = 0;
    g_win.last_picture = 0;
    g_win.stale_said = 0;
    if (g_notice_started) {
        notice_apply(decoder_now_ms());
        if (g_car.ready && !g_notice.on)
            window_set(0);
    } else if (g_car.ready)
        window_set(0);
    ui_unlock(ui);
    decoder_reset();
    if (mirror_session) {
        display_pause();
        mirror_session = 0;
        display_resume();
    }
}

static int run(void)
{
    notice_prepare();
    if (!g_opt.bench && car_open() != 0)
        return 2;
    notice_start();

    for (;;) {
        if (!g_opt.bench)
            truncate_or_create_marker(MIRROR_IDLE);
        if (g_opt.ready)
            truncate_or_create_marker(g_opt.ready);
        decoder_say("input: waiting for a writer on %s", g_opt.input);
        int fd;
        do
            fd = open(g_opt.input, O_RDONLY);
        while (fd < 0 && errno == EINTR && !g_quit);
        if (fd < 0) {
            if (!g_quit)
                decoder_say("input: %s: %s", g_opt.input, strerror(errno));
            break;
        }
        if (!g_opt.bench)
            unlink(MIRROR_IDLE);
        /* the info box at the start of a session: shown only with "Show info overlay" in iDrive's Settings
         * (panel-at-start in the package); ticking it also shows or hides it at once */
        if (!g_opt.bench)
            panel_files_at_start();
        const long long t0 = decoder_now_ms();
        const int end = read_session(fd);
        close(fd);
        if (g_opt.bench) {
            const double secs = (decoder_now_ms() - t0) / 1000.0;
            decoder_say("bench: %lu pictures in %.2f s, %.1f pictures/s, %lu errors", g_stat.total, secs,
                secs > 0 ? g_stat.total / secs : 0.0, g_stat.errors);
            return 0;
        }
        if (end < 0)
            break;
        decoder_say("input: writer closed, %lu pictures so far; window hidden until the next session", g_stat.total);
        session_close();
    }
    decoder_say("stopping: window hidden, stream closed");
    car_close();
    usleep(200000);
    return 0;
}
