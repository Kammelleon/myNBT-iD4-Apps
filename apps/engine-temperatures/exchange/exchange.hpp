// SPDX-License-Identifier: GPL-3.0-only
// bounded page requests for the temperature painter
#ifndef ENGINE_TEMPERATURES_EXCHANGE_HPP
#define ENGINE_TEMPERATURES_EXCHANGE_HPP
#include "apps/engine-temperatures/model/model.hpp"

namespace temperatures {
enum { request_bytes = 256, temperature_rows = 3, input_age_ms = 1500 };

struct Gauge {
    int value_c;
    Row warmup;
};

struct Panel {
    Gauge gauges[temperature_rows];
    TimerState timer;
    uint64_t elapsed_s;
};

struct Input {
    uint64_t stamp;
    unsigned owner, visit;
    Panel panel;
};

int formatInput(char* text, unsigned capacity, const Input& input);
bool parseInput(const char* text, unsigned size, Input& input);
bool sameGauges(const Panel& left, const Panel& right);
}
#endif
