/* SPDX-License-Identifier: GPL-3.0-only */
/* one authenticated stream per foreground request */
#include <stdio.h>
#include <string.h>
#include <monocypher.h>
#include "apps/android-auto-and-carplay/carplay/carplay.h"
#include "apps/android-auto-and-carplay/carplay/mirror/session.h"
#include "apps/android-auto-and-carplay/core/contract/mirror.h"

static unsigned number(const uint8_t* b)
{
    return (unsigned)b[0] << 24 | (unsigned)b[1] << 16 | (unsigned)b[2] << 8 | b[3];
}

static int read_key(uint8_t* key)
{
    FILE* f = fopen(MIRROR_KEY, "rb");
    if (!f)
        return -1;
    const int ok = fread(key, 1, 16, f) == 16 && fgetc(f) == EOF && !ferror(f);
    fclose(f);
    return ok ? 0 : -1;
}

static void derive(uint8_t* out, const char* role, uint8_t* seed, const uint8_t* key)
{
    memcpy(seed, role, 3);
    crypto_blake2b_keyed(out, 32, key, 16, seed, 35);
}

static int exchange(struct mirror_link* link, const uint8_t* key)
{
    uint8_t hello[20], reply[48], seed[35], tag[32], peer[32];
    const long long end = mirror_clock() + 1800;
    if (mirror_read(link, hello, 20, end) || memcmp(hello, "MIR2", 4))
        return -1;
    memcpy(seed + 3, hello + 4, 16);
    cp_random(reply, 16);
    memcpy(seed + 19, reply, 16);
    derive(reply + 16, "NBT", seed, key);
    derive(tag, "PI3", seed, key);
    if (net_send(link->socket, reply, 48) || mirror_read(link, peer, 32, end) || crypto_verify32(tag, peer))
        return -1;
    derive(link->secret, "AU2", seed, key);
    derive(tag, "PIN", seed, key);
    FILE* f = fopen(MIRROR_PIN, "w");
    if (!f)
        return -1;
    fprintf(f, "%u %u\n", link->id, 100000 + number(tag) % 900000);
    return fclose(f);
}

int mirror_pair(struct mirror_link* link)
{
    uint8_t key[16];
    int result = read_key(key) ? -1 : exchange(link, key);
    crypto_wipe(key, sizeof(key));
    return result;
}

int mirror_record(struct mirror_link* link, uint8_t* record)
{
    uint8_t tag[32];
    const long long end = mirror_clock() + (link->sequence ? 1300 : 45000);
    if (mirror_read(link, record, 8, end))
        return -1;
    const unsigned field = number(record + 4);
    const unsigned size = field & 0x7fffffffu;
    if ((field >> 31) && size != MIRROR_PCM_BYTES)
        return -1;
    if (number(record) != link->sequence || size > MIRROR_MAX || mirror_read(link, record + 8, size + 32, end))
        return -1;
    crypto_blake2b_keyed(tag, 32, link->secret, 32, record, size + 8);
    if (crypto_verify32(tag, record + size + 8) || ++link->sequence == 0)
        return -1;
    link->audio = field >> 31;
    return (int)size;
}
