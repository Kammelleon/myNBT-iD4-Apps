/* SPDX-License-Identifier: GPL-3.0-only */
/* exclusive wireless media input through the existing NCM stack */
#include <errno.h>
#include "apps/android-auto-and-carplay/carplay/audio/audio.h"
#include <fcntl.h>
#include <stdlib.h>
#include <string.h>
#include "apps/android-auto-and-carplay/carplay/carplay.h"
#include "apps/android-auto-and-carplay/carplay/mirror/mirror.h"
#include "apps/android-auto-and-carplay/carplay/mirror/session.h"
#include "apps/android-auto-and-carplay/core/contract/mirror.h"

static int active(unsigned id)
{
    return id && !g_stop && !usb_gone() && id == mirror_allowed();
}

int mirror_read(struct mirror_link* link, uint8_t* data, unsigned size, long long end)
{
    while (size && active(link->id) && mirror_clock() < end) {
        const int n = net_recv(link->socket, data, size, 60);
        if (n == -2)
            continue;
        if (n <= 0)
            return -1;
        size -= (unsigned)n;
        data += n;
    }
    return size ? -1 : 0;
}

static int send_picture(int fd, const uint8_t* data, unsigned size, unsigned id)
{
    const long long end = mirror_clock() + 250;
    while (size && active(id) && mirror_clock() < end) {
        const ssize_t n = write(fd, data, size > 4096 ? 4096 : size);
        if (n < 0 && (errno == EAGAIN || errno == EINTR)) {
            usleep(2000);
            continue;
        }
        if (n <= 0)
            return -1;
        size -= (unsigned)n;
        data += n;
    }
    return size ? -1 : 0;
}

static int play(struct mirror_link* link, uint8_t* data)
{
    int fd = -1;
    const unsigned id = link->id;
    const unsigned prefix[2] = {0x3152494d, id};
    while (active(id)) {
        const int n = mirror_record(link, data);
        if (n < 0)
            break;
        if (!n)
            continue;
        if (link->audio) {
            if (fd >= 0 && g_opt.audio)
                mirror_pcm((const short*)(data + 8), (unsigned)n / 4);
            continue;
        }
        if (n < 12 || memcmp(data + 8 + n - 6, "\0\0\0\1\11\360", 6))
            break;
        if (fd < 0) {
            if (access(MIRROR_IDLE, F_OK) || (data[12] & 31) != 7)
                break;
            fd = open(g_opt.fifo, O_WRONLY | O_NONBLOCK);
            if (fd < 0 || send_picture(fd, (const uint8_t*)prefix, sizeof(prefix), id))
                break;
        }
        if (send_picture(fd, data + 8, (unsigned)n, id))
            break;
    }
    mirror_audio_stop();
    if (fd >= 0)
        close(fd);
    mirror_audio_join();
    return active(id) ? 1 : 0;
}

int mirror_run(unsigned id)
{
    struct mirror_link link = {.id = id};
    int result = 1;
    const int server = net_tcp_listen(7162, NULL);
    if (server < 0)
        return 1;
    const long long end = mirror_clock() + 22000;
    while (active(id) && mirror_clock() < end) {
        link.socket = net_accept(server, NULL, 150);
        if (link.socket == -2)
            continue;
        if (link.socket < 0)
            break;
        if (!mirror_pair(&link)) {
            uint8_t* data = malloc(MIRROR_MAX + 40);
            if (data)
                result = play(&link, data);
            free(data);
            net_close(link.socket);
            break;
        }
        net_close(link.socket);
    }
    unlink(MIRROR_PIN);
    net_close(server);
    return result;
}
