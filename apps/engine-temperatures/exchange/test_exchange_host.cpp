// SPDX-License-Identifier: GPL-3.0-only
// verify bounded versioned input and strict round trips
#include "apps/engine-temperatures/exchange/exchange.hpp"
#include <assert.h>
#include <string.h>

using namespace temperatures;

int main() {
    Input input = {123456789, 345, 7,
                   {{{79, {warming, 36, 3}}, {-18, {cold, -2, no_eta}},
                     {missing, {unavailable, 0, no_eta}}}, running, 451}};
    const char expected[] = "NBT-TEMPERATURES 1\n123456789 345 7\n79 2 36 3\n-18 1 -2 -1\n-1000 0 0 -1\n1 451\n";
    char text[request_bytes + 1];
    const unsigned size = formatInput(text, sizeof text, input);
    assert(size == sizeof expected - 1 && !strcmp(text, expected));
    assert(!formatInput(text, 30, input));
    Input output;
    assert(parseInput(expected, size, output));
    assert(output.stamp == input.stamp && output.owner == input.owner && output.visit == input.visit);
    assert(sameGauges(output.panel, input.panel) && output.panel.timer == running && output.panel.elapsed_s == 451);
    for (unsigned n = 0; n < size; ++n) assert(!parseInput(expected, n, output));
    assert(!parseInput(expected, size + 1, output));

    strcpy(text, expected);
    text[17] = '2';
    assert(!parseInput(text, size, output));
    strcpy(text, expected);
    strstr(text, "-18")[1] = '9';
    assert(!parseInput(text, size, output));
    strcpy(text, expected);
    strstr(text, "451")[2] = ' ';
    assert(!parseInput(text, size, output));
    strcpy(text, expected);
    memset(strstr(text, "1234"), '9', 205);
    strcpy(text + 224, " 345 7\n79 2 36 3\n-18 1 -2 -1\n");
    assert(!parseInput(text, strlen(text), output));
    assert(!parseInput(text, request_bytes, output));
    assert(output.visit == input.visit);
}
