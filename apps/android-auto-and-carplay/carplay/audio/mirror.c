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
static long long received_ms, audible_ms = -1000;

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

static long long feed(struct queue* q)
{
    static short pcm[sizeof(pending) / sizeof(short)];
    pthread_mutex_lock(&lock);
    const unsigned frames = count;
    const long long at = received_ms, heard = audible_ms;
    memcpy(pcm, pending, frames * 4);
    count = 0;
    pthread_mutex_unlock(&lock);
    if (!frames || ms_now() - at > 100)
        return heard;
    if (!q->in || at - q->last_in > 150) {
        q->rd = q->count = input.pos = 0;
        q->waiting = 1;
        input.prev_l = pcm[0];
        input.prev_r = pcm[1];
    }
    for (unsigned i = 0; i < frames; ++i)
        resample(&input, q, pcm[2 * i], pcm[2 * i + 1]);
    q->last_in = at;
    q_trim(q);
    return heard;
}

static void output(struct queue* q)
{
    if (audio_prepare(1) || !q->cap)
        return;
    q->cut_to = q->reserve = RATE * 60 / 1000;
    q->max_q = RATE * 140 / 1000;
    flag_clear(OUT_OPEN_FLAG);
    raise_priority();
    long long progress_ms = ms_now(), next_want = 0, retry_open = 0;
    int announced = 0;
    while (playing()) {
        audio_gain_poll();
        const long long heard = feed(q);
        const long long now = ms_now();
        const int active = now - heard < (announced ? 500 : 100);
        if (active != announced) {
            flag_set(RAM3_MEDIA, active ? "2\n" : "3\n");
            announced = active;
        }
        if (now >= next_want)
            main_follow_source(now, &next_want, &retry_open, 1);
        if (!g_main.h) {
            q->count = 0;
            q->waiting = 1;
            sleep_ms(20);
            progress_ms = ms_now();
            continue;
        }
        if (!playing())
            break;
        const int result = pump(&g_main, g_main.multich ? fill_multi : mix_main);
        if (result < 0)
            break;
        if (result)
            progress_ms = ms_now();
        else if (ms_now() - progress_ms > 300) {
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
    mirror_audio_stop();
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
    const int sound = audible(pcm, frames);
    if ((attempted ? !started : !sound) || pthread_mutex_trylock(&lock))
        return;
    if (!stopping) {
        const long long now = ms_now();
        if (count + frames > 3 * 960 || now - received_ms > 100)
            count = 0;
        memcpy(pending + 2 * count, pcm, frames * 4);
        count += frames;
        received_ms = now;
        if (sound)
            audible_ms = now;
    }
    pthread_mutex_unlock(&lock);
    if (!attempted) {
        attempted = 1;
        started = !pthread_create(&g_main_thread, NULL, run, NULL);
        if (!started)
            say("mirror: cannot start audio thread");
    }
}

void mirror_audio_stop(void)
{
    pthread_mutex_lock(&lock);
    stopping = 1;
    count = 0;
    pthread_mutex_unlock(&lock);
}

void mirror_audio_join(void)
{
    if (started)
        pthread_join(g_main_thread, NULL);
    started = 0;
}
