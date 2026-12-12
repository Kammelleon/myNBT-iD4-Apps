// SPDX-License-Identifier: GPL-3.0-only
// serialize and validate the temperature page's versioned RAM record
#include "apps/engine-temperatures/exchange/exchange.hpp"
#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

namespace temperatures {
namespace {
const char version[] = "NBT-TEMPERATURES 1\n";

bool field(const char*& p, char separator, long long lo, long long hi, long long& out) {
    if (*p != '-' && (*p < '0' || *p > '9')) return false;
    char* end = 0;
    errno = 0;
    const long long n = strtoll(p, &end, 10);
    if (end == p || *end != separator || errno == ERANGE || n < lo || n > hi) return false;
    p = end + 1;
    out = n;
    return true;
}

bool gauge(const char*& p, Gauge& out) {
    long long value, state, trend, eta;
    if (!field(p, ' ', missing, 200, value) || (value < -40 && value != missing) ||
        !field(p, ' ', unavailable, ready, state) ||
        !field(p, ' ', -10000, 10000, trend) || !field(p, '\n', no_eta, 30, eta)) return false;
    if (value == missing && (state != unavailable || trend || eta != no_eta)) return false;
    out.value_c = int(value);
    const Row row = {WarmState(state), int(trend), int(eta)};
    out.warmup = row;
    return true;
}
}

int formatInput(char* text, unsigned capacity, const Input& input) {
    int size = snprintf(text, capacity, "%s%llu %u %u\n", version,
                        static_cast<unsigned long long>(input.stamp), input.owner, input.visit);
    if (size < 0 || unsigned(size) >= capacity) return 0;
    for (unsigned i = 0; i < temperature_rows; ++i) {
        const Gauge& g = input.panel.gauges[i];
        const int n = snprintf(text + size, capacity - size, "%d %d %d %d\n",
                               g.value_c, g.warmup.state, g.warmup.trend_tenths_per_min, g.warmup.eta_min);
        if (n < 0 || unsigned(n) >= capacity - size) return 0;
        size += n;
    }
    const int n = snprintf(text + size, capacity - size, "%d %llu\n", input.panel.timer,
                           static_cast<unsigned long long>(input.panel.elapsed_s));
    return n >= 0 && unsigned(n) < capacity - size ? size + n : 0;
}

bool parseInput(const char* text, unsigned size, Input& input) {
    const unsigned version_bytes = sizeof version - 1;
    if (size <= version_bytes || size >= request_bytes || memcmp(text, version, version_bytes) ||
        memchr(text, 0, size)) return false;
    char buffer[request_bytes];
    memcpy(buffer, text, size);
    buffer[size] = 0;
    const char* p = buffer + version_bytes;
    Input parsed;
    long long stamp, owner, visit, timer, elapsed;
    if (!field(p, ' ', 1, LLONG_MAX, stamp) || !field(p, ' ', 2, INT_MAX, owner) ||
        !field(p, '\n', 1, UINT_MAX, visit)) return false;
    parsed.stamp = stamp;
    parsed.owner = owner;
    parsed.visit = visit;
    for (unsigned i = 0; i < temperature_rows; ++i) {
        if (!gauge(p, parsed.panel.gauges[i])) return false;
    }
    if (!field(p, ' ', hidden, warm_after, timer) || !field(p, '\n', 0, LLONG_MAX, elapsed) || *p) return false;
    parsed.panel.timer = TimerState(timer);
    parsed.panel.elapsed_s = elapsed;
    input = parsed;
    return true;
}

bool sameGauges(const Panel& left, const Panel& right) {
    for (unsigned i = 0; i < temperature_rows; ++i) {
        const Gauge& a = left.gauges[i];
        const Gauge& b = right.gauges[i];
        if (a.value_c != b.value_c || a.warmup.state != b.warmup.state ||
            a.warmup.trend_tenths_per_min != b.warmup.trend_tenths_per_min ||
            a.warmup.eta_min != b.warmup.eta_min) return false;
    }
    return true;
}
}
