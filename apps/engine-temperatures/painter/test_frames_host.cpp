// SPDX-License-Identifier: GPL-3.0-only
// render the four documentation states and the optional third gauge
#include "apps/engine-temperatures/painter/painter.hpp"
#include "platform/picture/picture.hpp"
#include <assert.h>
#include <string.h>

using namespace temperatures;

static unsigned render(const Panel& panel, const char* name) {
    static unsigned char png[max_bytes];
    const int size = drawPanel(panel, png, sizeof png);
    assert(size > 57 && size < max_bytes);
    char file[80];
    snprintf(file, sizeof file, "out/%s.png", name);
    FILE* out = fopen(file, "wb");
    assert(out && fwrite(png, 1, size, out) == unsigned(size) && !fclose(out));
    printf("temperature PNG %s: %d bytes\n", name, size);
    return digest(png, size);
}

int main() {
    const Gauge absent = {missing, {unavailable, 0, no_eta}};
    const Panel cold_panel = {{{42, {cold, 0, no_eta}}, {28, {cold, 0, no_eta}}, absent}, running, 49};
    const Panel warming_panel = {{{84, {warming, 32, 2}}, {76, {warming, 40, 2}}, absent}, running, 252};
    const Panel ready_panel = {{{106, {ready, 0, no_eta}}, {98, {ready, 0, no_eta}}, absent}, warm_after, 401};
    const Panel unavailable_panel = {{{-7, {cold, 0, no_eta}}, absent, absent}, hidden, 0};
    Panel transmission_panel = ready_panel;
    transmission_panel.gauges[2].value_c = 72;
    const Row transmission_warmup = {warming, 24, 4};
    transmission_panel.gauges[2].warmup = transmission_warmup;

    const unsigned a = render(cold_panel, "engine-temperatures-cold");
    const unsigned b = render(warming_panel, "engine-temperatures");
    const unsigned c = render(ready_panel, "engine-temperatures-hot");
    const unsigned d = render(unavailable_panel, "engine-temperatures-unavailable");
    const unsigned e = render(transmission_panel, "engine-temperatures-transmission");
    assert(a != b && b != c && c != d && c != e);
    assert(c == render(ready_panel, "engine-temperatures-hot"));

    unsigned char too_small[100];
    assert(!drawPanel(ready_panel, too_small, sizeof too_small));
}
