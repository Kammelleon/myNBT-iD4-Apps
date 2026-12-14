/* SPDX-License-Identifier: GPL-3.0-only */
/* private record authentication */
#ifndef CP_MIRROR_SESSION_H
#define CP_MIRROR_SESSION_H
#include <stdint.h>
struct mirror_link {
    int socket;
    unsigned id;
    uint8_t secret[32];
    unsigned sequence;
    int audio;
};
int mirror_read(struct mirror_link* link, uint8_t* data, unsigned size, long long end);
int mirror_pair(struct mirror_link* link);
int mirror_record(struct mirror_link* link, uint8_t* record);
#define MIRROR_PCM_BYTES 3840u
#define MIRROR_MAX (900u * 1024)
#endif
