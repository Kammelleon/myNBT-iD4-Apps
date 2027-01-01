// SPDX-License-Identifier: GPL-3.0-only
// every reading of the style in both unit systems
#include "apps/modo-sovietico/gauges/gauges.hpp"
#include "apps/modo-sovietico/test_drawn.hpp"

int main() {
    sport_page::testDrawn(56400, 56130);
    puts("Modo Sovietico gauges verified");
}
