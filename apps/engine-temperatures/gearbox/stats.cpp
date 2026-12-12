// SPDX-License-Identifier: GPL-3.0-only
// bounded counters and response latency statistics
#include "apps/engine-temperatures/gearbox/gearbox.h"
#include <algorithm>

namespace gearbox {

void Stats::answer(const tunnel::Reply& reply) {
    switch (reply.status) {
        case tunnel::Positive: ++positive; break;
        case tunnel::OuterNegative:
        case tunnel::InnerNegative: ++negative; break;
        case tunnel::Timeout: ++timeout; return;
        default: return;
    }
    if (count < sizeof answer_ms / sizeof *answer_ms) answer_ms[count++] = reply.took_ms;
}

int Stats::medianMs() const {
    if (!count) return -1;
    int sorted[sizeof answer_ms / sizeof *answer_ms];
    std::copy(answer_ms, answer_ms + count, sorted);
    std::sort(sorted, sorted + count);
    return (sorted[(count - 1) / 2] + sorted[count / 2]) / 2;
}

int Stats::maxMs() const {
    return count ? *std::max_element(answer_ms, answer_ms + count) : -1;
}

}
