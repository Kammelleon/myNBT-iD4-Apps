// SPDX-License-Identifier: GPL-3.0-only
#ifndef ENGINE_TEMPERATURES_PARSER_HPP
#define ENGINE_TEMPERATURES_PARSER_HPP

#include "apps/engine-temperatures/page/temperatures.hpp"

namespace temperatures {
template<class Char>
bool take(const Char*& input, const char* token) {
    while (*input == ' ' || *input == '\t' || *input == '\n' || *input == '\r') ++input;
    const Char* next = input;
    while (*token) if (*next++ != *token++) return false;
    input = next;
    return true;
}

template<class Char>
bool number(const Char*& input, int& value) {
    if (!take(input, ":")) return false;
    if (take(input, "null")) return true;
    const bool negative = *input == '-';
    if (negative) ++input;
    if (*input < '0' || *input > '9') return false;
    if (*input == '0' && input[1] >= '0' && input[1] <= '9') return false;
    int n = 0;
    do {
        n = n * 10 + (*input++ - '0');
        if (n > 999) return false;
    } while (*input >= '0' && *input <= '9');
    if (negative) n = -n;
    if (n >= -40 && n <= 200) value = n;
    return true;
}

// The HMI has already converted the two fields to degrees Celsius.
template<class Char>
Readings parse(const Char* input) {
    Readings result;
    if (!input || !take(input, "{") || !take(input, "\"temperature\"") ||
        !take(input, ":") || !take(input, "{")) return Readings();
    bool engine = false, oil = false;
    do {
        if (!engine && take(input, "\"engine\"")) {
            engine = true;
            if (!number(input, result.coolant)) return Readings();
        } else if (!oil && take(input, "\"oil\"")) {
            oil = true;
            if (!number(input, result.oil)) return Readings();
        } else return Readings();
    } while (take(input, ","));
    if (!take(input, "}") || !take(input, "}") || !take(input, "") || *input) return Readings();
    return result;
}
}
#endif
