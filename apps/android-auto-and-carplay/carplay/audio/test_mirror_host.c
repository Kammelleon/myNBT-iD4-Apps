/* SPDX-License-Identifier: GPL-3.0-only */
/* real media queue and interpolation with a simulated A2I output */
#include <assert.h>
#include "apps/android-auto-and-carplay/carplay/audio/mirror.c"

volatile int g_stop;
volatile int g_gain_q12 = 4096;
struct gain_lim g_main_lim;
struct out g_main;
struct callshm* g_cs;
pthread_t g_main_thread;
int g_rate;
static int failure, opens, closes, media, opened, errors;
static short samples[1920];
static pthread_mutex_t state = PTHREAD_MUTEX_INITIALIZER;

void say(const char* fmt, ...) { (void)fmt; ++errors; }
void callshm_put(int v) { (void)v; }
void raise_priority(void) {}
void audio_gain_poll(void) {}
void lim_reset(struct gain_lim* lim, double gain) { (void)lim; (void)gain; }
void fill_multi(short* out, unsigned n) { (void)out; (void)n; }
void mix_main(short* out, unsigned n) { (void)out; (void)n; }
long long ms_now(void) { return 1000; }

int audio_prepare(int mirror)
{
    assert(mirror);
    q_init(&g_q[Q_MEDIA], "media", RATE, 0);
    return failure == 1;
}

int open_media(struct out* o, int report_retry)
{
    assert(!report_retry);
    ++opens;
    if (failure == 2)
        return -1;
    o->h = o;
    return 0;
}

void out_close(struct out* o)
{
    if (o->h)
        ++closes;
    o->h = NULL;
}

void flag_set(const char* path, const char* text)
{
    pthread_mutex_lock(&state);
    if (!strcmp(path, RAM3_MEDIA)) {
        assert(opened && !strcmp(text, "2\n"));
        media = 1;
    } else
        opened = 1;
    pthread_mutex_unlock(&state);
}

void flag_clear(const char* path)
{
    pthread_mutex_lock(&state);
    if (!strcmp(path, RAM3_MEDIA))
        media = 0;
    else
        opened = 0;
    pthread_mutex_unlock(&state);
}

int pump(struct out* o, void (*fill)(short*, unsigned))
{
    (void)o;
    (void)fill;
    usleep(1000);
    return failure == 3 ? -1 : 1;
}

static void wait_for(int active, unsigned frames)
{
    for (int i = 0; i < 1000; ++i) {
        pthread_mutex_lock(&state);
        const int match = active ? media : !media && !opened;
        pthread_mutex_unlock(&state);
        if (match && (!frames || g_q[Q_MEDIA].count == frames))
            return;
        usleep(1000);
    }
    assert(0);
}

int main(int argc, char** argv)
{
    assert(argc == 3);
    g_rate = atoi(argv[1]);
    failure = atoi(argv[2]);
    mirror_pcm(samples, 960);
    assert(!attempted);
    for (int i = 0; i < 960; ++i) {
        samples[2*i] = 100 + i;
        samples[2*i+1] = -100 - i;
    }
    mirror_pcm(samples, 960);
    struct queue* q = &g_q[Q_MEDIA];
    if (!failure || failure == 4) {
        wait_for(1, RATE / 50);
        assert(q->waiting && q->reserve == (unsigned)RATE * 3 / 50);
        assert(q->buf[0] == 100 && q->buf[1] == -100);
        assert(q->buf[200] == 99 + 4800000 / RATE && q->buf[201] == -q->buf[200]);
        if (failure == 4) {
            for (int i = 0; i < 12; ++i) {
                mirror_pcm(samples, 960);
                usleep(3000);
            }
            wait_for(0, 0);
        }
    } else
        usleep(30000);
    mirror_audio_stop();
    assert(!started && !q->count && !media && !opened);
    assert(opens == (failure != 1) && closes == (failure != 1 && failure != 2));
    assert(errors == (failure == 4));
    mirror_pcm(samples, 960);
    assert(!started);
    free(q->buf);
    return 0;
}
