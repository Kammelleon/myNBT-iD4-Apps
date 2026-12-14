/* SPDX-License-Identifier: GPL-3.0-only */
/* read the Pi test stream from standard input with the production verifier */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "apps/android-auto-and-carplay/carplay/mirror/session.h"

int mirror_read(struct mirror_link* link, uint8_t* data, unsigned size, long long end)
{
    (void)link;
    (void)end;
    return fread(data, 1, size, stdin) == size ? 0 : -1;
}

int main(void)
{
    static uint8_t record[MIRROR_MAX + 40];
    struct mirror_link link = {0};
    assert(mirror_record(&link, record) == 5 && !link.audio);
    assert(!memcmp(record + 8, "video", 5));
    assert(mirror_record(&link, record) == MIRROR_PCM_BYTES && link.audio);
    assert(record[8] == 1 && record[8 + MIRROR_PCM_BYTES - 1] == 4);
    assert(!mirror_record(&link, record) && !link.audio);
    assert(mirror_record(&link, record) == MIRROR_PCM_BYTES && !link.audio);
    assert(mirror_record(&link, record) == -1 && link.sequence == 4);
    return 0;
}
