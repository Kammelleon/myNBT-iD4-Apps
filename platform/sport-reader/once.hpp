// SPDX-License-Identifier: GPL-3.0-only
// one-shot reads for control unit identification
#ifndef PLATFORM_SPORT_READER_ONCE_HPP
#define PLATFORM_SPORT_READER_ONCE_HPP

#include "platform/sport-reader/transport.hpp"
#include <stdlib.h>
#include <string.h>

namespace sport {

// "--once" alone asks every channel, "--once <mask>" the channels of the mask; 0 means no valid request
inline unsigned onceMask(int argc, char** argv) {
    if (argc < 2 || argc > 3 || strcmp(argv[1], "--once")) return 0;
    if (argc == 2) return allChannels();
    char* end = NULL;
    const unsigned long mask = strtoul(argv[2], &end, 10);
    return argv[2][0] >= '1' && argv[2][0] <= '9' && !*end && mask <= allChannels() ? unsigned(mask) : 0;
}

// every asked channel has a value or a refusal from its control unit
inline bool complete(const Samples& samples, unsigned mask) {
    for (unsigned i = 0; i < channelCount; ++i)
        if ((mask & bit(i)) && !samples.time_ms[i] && !(samples.refused & bit(i))) return false;
    return true;
}

// a page asks such a unit again later, a one-shot read ends with it
inline bool unitSilent(const Event& event) {
    return event.error && !strcmp(event.error, "hu-nrc") && event.nrc == kUnitSilent;
}

inline Status onceFailure(Status status, const Event& event) {
    if (unitSilent(event)) return kSubnetNoResponse;
    if (status != kExchange || !event.error) return status;
    if (!strcmp(event.error, "timeout")) return kSilent;
    if (!strcmp(event.error, "hu-nrc")) return kHeadUnitRefused;
    return status;
}

// reads the mask once and writes one record to out; holds the lock past the last exchange
Status readOnce(Transport& tunnel, unsigned mask, int out, const volatile sig_atomic_t* stop);

}

#endif
