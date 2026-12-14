/* SPDX-License-Identifier: GPL-3.0-only */
/* on-demand CarPlay media output for a single foreground mirror */
#include "apps/android-auto-and-carplay/carplay/audio/audio.h"
#include "apps/android-auto-and-carplay/carplay/audio/engine.h"

static struct stream input = {.rate = STEREO_RATE};
static int attempted, started;
static pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;
static int stopping;   /* under lock */
static short pending[3 * 960 * 2];
static unsigned count;
static long long received_ms;

static int audible(const short* pcm, unsigned frames)
{
    /* conversion to 16 bits can dither digital silence */
    for (unsigned i = 0; i < frames * 2; ++i)
        if (pcm[i] > 4 || pcm[i] < -4)
            return 1;
    return 0;
}

static int playing(void)
{
    pthread_mutex_lock(&lock);
    const int run = !stopping && !g_stop;
    pthread_mutex_unlock(&lock);
    return run;
}

static int feed(struct queue* q)
{
    static short pcm[sizeof(pending) / sizeof(short)];
    pthread_mutex_lock(&lock);
    const unsigned frames = count;
    const long long at = received_ms;
    memcpy(pcm, pending, frames * 4);
    count = 0;
    pthread_mutex_unlock(&lock);
    if (!frames || ms_now() - at > 100)
        return 0;
    if (!q->in || at - q->last_in > 150) {
        q->rd = q->count = input.pos = 0;
        q->waiting = 1;
        input.prev_l = pcm[0];
        input.prev_r = pcm[1];
    }
    for (unsigned i = 0; i < frames; ++i)
        resample(&input, q, pcm[2 * i], pcm[2 * i + 1]);
    q->last_in = at;
    if (q->count <= q->max_q)
        return 0;
    say("mirror: media queue overflow");
    return -1;
}

static void output(struct queue* q)
{
    if (audio_prepare(1))
        return;
    if (!q->cap) {
        say("mirror: no media queue");
        return;
    }
    q->reserve = RATE * 60 / 1000;
    q->max_q = RATE * 140 / 1000;
    audio_gain_poll();
    lim_reset(&g_main_lim, (double)g_gain_q12 / 4096.0);
    if (!playing() || open_media(&g_main, 0) || !playing())
        return;
    flag_set(OUT_OPEN_FLAG, g_main.endpoint);
    raise_priority();
    long long progress_ms = ms_now();
    int announced = 0;
    while (playing()) {
        audio_gain_poll();
        if (feed(q))
            break;
        const int result = pump(&g_main, g_main.multich ? fill_multi : mix_main);
        if (result < 0)
            break;
        if (result) {
            progress_ms = ms_now();
            if (announced && progress_ms - q->last_in > 500) {
                flag_set(RAM3_MEDIA, "3\n");
                announced = 0;
            }
            if (!announced && q->in && progress_ms - q->last_in < 100 && playing()) {
                flag_set(RAM3_MEDIA, "2\n");
                announced = 1;
            }
        } else if (ms_now() - progress_ms > 300) {
            say("mirror: media output stalled");
            break;
        }
    }
}

static void* run(void* unused)
{
    (void)unused;
    struct queue* q = &g_q[Q_MEDIA];
    output(q);
    pthread_mutex_lock(&lock);
    stopping = 1;
    count = 0;
    pthread_mutex_unlock(&lock);
    q->rd = q->count = 0;
    q->waiting = 1;
    flag_clear(RAM3_MEDIA);
    flag_clear(OUT_OPEN_FLAG);
    out_close(&g_main);
    return NULL;
}

void mirror_pcm(const short* pcm, unsigned frames)
{
    if (!frames || frames > 960)
        return;
    if (!attempted) {
        if (!audible(pcm, frames))
            return;
        attempted = 1;
        started = !pthread_create(&g_main_thread, NULL, run, NULL);
        if (!started)
            say("mirror: cannot start audio thread");
    }
    if (!started || pthread_mutex_trylock(&lock))
        return;
    if (!stopping) {
        const long long now = ms_now();
        if (count + frames > 3 * 960 || now - received_ms > 100)
            count = 0;
        memcpy(pending + 2 * count, pcm, frames * 4);
        count += frames;
        received_ms = now;
    }
    pthread_mutex_unlock(&lock);
}

void mirror_audio_stop(void)
{
    if (!started)
        return;
    pthread_mutex_lock(&lock);
    stopping = 1;
    pthread_mutex_unlock(&lock);
    pthread_join(g_main_thread, NULL);
    started = 0;
}
