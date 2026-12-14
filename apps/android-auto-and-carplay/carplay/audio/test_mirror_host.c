/* SPDX-License-Identifier: GPL-3.0-only */
/* real media queue and interpolation with a simulated A2I output */
#include <assert.h>
#include <semaphore.h>
#include "apps/android-auto-and-carplay/carplay/audio/mirror.c"

volatile int g_stop, g_gain_q12 = 4096;
struct gain_lim g_main_lim;
struct callshm* g_cs;
struct cp_options g_opt = {.aux_source = 0xf3};
struct rate_step g_rs;
int g_rate;
static int failure, opens, closes, media, opened, want, phone;
static long long now_ms = 1000;
static short samples[1920], silence[1920];
static sem_t blocked, resume;

#define access(path, mode) (want && !strcmp(path, OUT_WANT_FLAG) ? 0 : -1)
#include "apps/android-auto-and-carplay/carplay/audio/output_threads.c"
#undef access
#include "apps/android-auto-and-carplay/carplay/audio/output.c"

void say(const char* fmt, ...) { (void)fmt; }
void callshm_put(int v) { (void)v; }
void raise_priority(void) {}
void audio_gain_poll(void) {}
void lim_reset(struct gain_lim* lim, double gain) { (void)lim; (void)gain; }
void fill_multi(short* out, unsigned n) { (void)out; (void)n; }
void mix_main(short* out, unsigned n) { (void)out; (void)n; }
long long ms_now(void) { return now_ms; }
int file_read(const char* path, void* buf, unsigned size)
{
    assert(!strcmp(path, SOURCE_FILE) && size >= 2);
    return snprintf(buf, size, "%02x", phone ? 0xf3 : 0x10);
}

static int open_output(void** h, const struct a2i_config* c)
{
    assert(c->timeout_ms == (attempted ? 100 : 2000));
    ++opens;
    *h = h;
    return failure == 2 && attempted;
}
static int close_output(void** h) { assert(*h); ++closes; return 0; }

int audio_prepare(int mirror)
{
    assert(mirror);
    q_init(&g_q[Q_MEDIA], "media", RATE, 0);
    return failure == 1;
}

void flag_set(const char* path, const char* text)
{
    if (!strcmp(path, RAM3_MEDIA)) media = text ? atoi(text) : 0;
    else opened = text != NULL;
}
void flag_clear(const char* path) { flag_set(path, NULL); }

void sleep_ms(unsigned ms)
{
    assert(ms == 20);
    sem_post(&blocked);
    sem_wait(&resume);
}

int pump(struct out* o, void (*fill)(short*, unsigned))
{
    assert(opened && o->h && fill == fill_multi);
    sleep_ms(20);
    return failure == 3 ? -1 : 1;
}

static void step(const short* pcm)
{
    now_ms += 20;
    mirror_pcm(pcm, 960);
    sem_post(&resume);
    sem_wait(&blocked);
}

static void switch_source(void)
{
    assert(media == 2 && !opened && !opens);
    want = 1;
    step(samples);
    assert(opened && opens == 1);
    want = 0;
    phone = 1;
    step(samples);
    assert(opened && opens == 1);
    phone = 0;
    step(samples);
    assert(!opened && closes == 1);
    now_ms += 500;
    step(silence);
    assert(media == 3);
    step(silence);
    assert(media == 3);
    step(samples);
    assert(media == 2 && !opened);
}

int main(int argc, char** argv)
{
    assert(argc == 3);
    alarm(5);
    g_rate = atoi(argv[1]);
    failure = atoi(argv[2]);
    sem_init(&blocked, 0, 0);
    sem_init(&resume, 0, 0);
    g_a2i.open = open_output;
    g_a2i.close = close_output;
    strcpy(g_main.endpoint, "input_multich_0");
    assert(!out_open(&g_main));
    out_close(&g_main);
    opens = closes = 0;
    want = failure != 0;
    mirror_pcm(silence, 960);
    assert(!attempted);
    for (int i = 0; i < 960; ++i)
        samples[2*i+1] = -(samples[2*i] = 100 + i);
    mirror_pcm(samples, 960);
    struct queue* q = &g_q[Q_MEDIA];
    if (failure != 1) {
        sem_wait(&blocked);
        if (!failure) switch_source();
        if (failure == 2) assert(opens == 2 && !opened);
        if (failure == 4) {
            assert(q->waiting && q->count == (unsigned)RATE / 50);
            assert(q->buf[0] == 100 && q->buf[1] == -100);
            assert(q->buf[200] == 99 + 4800000 / RATE && q->buf[201] == -q->buf[200]);
            for (int i = 0; i < 7; ++i)
                step(samples);
            assert(g_media_cut && q->dropped && q->count == (unsigned)RATE * 3 / 50);
            step(silence);
            assert(q->count > q->reserve && media == 2);
        }
        if (failure != 3) mirror_audio_stop();
        assert(started && (failure == 3 || !playing()));
        sem_post(&resume);
    }
    mirror_audio_join();
    assert(!started && !q->count && !media && !opened);
    assert(closes == (failure != 1 && failure != 2));
    mirror_pcm(samples, 960);
    assert(!started);
    free(q->buf);
    return 0;
}
