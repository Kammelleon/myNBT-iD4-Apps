// SPDX-License-Identifier: GPL-3.0-only
// rows, peaks, glowing arcs and the point of the Classic page
#define STYLE_CLASSIC
#include "apps/g-force/page/page.hpp"
#include <assert.h>
#include <stdio.h>

using namespace sport_page;
const Files sport_page::files =
    SPORT_PAGE_FILES(".", "force.so", "want", "did", "loaded", "page.log", "reader", "force");

static void reads(const Force& screen, unsigned first, const char* const* texts, unsigned count) {
    for (unsigned i = 0; i < count; ++i) {
        const char* const shown = screen.text(first + i);
        if (strcmp(shown, texts[i])) printf("%u: %s, not %s\n", first + i, shown, texts[i]);
        assert(!strcmp(shown, texts[i]));
    }
}

static unsigned tile(const unsigned* ids) {
    unsigned found = 99;
    for (unsigned i = 0; i < pull::tiles; ++i) {
        if (ids[7 + i] == Meter::points) continue;
        assert(found == 99);
        found = i;
    }
    return found;
}

static void shown() {
    Force screen;
    unsigned ids[Meter::count];
    screen.blank(ids);
    const char* const none[] = {"-", "-", "-", "-"}, *const empty[] = {"", "", "", ""};
    reads(screen, Meter::values, none, 4);
    reads(screen, Meter::peak, none, 4);
    reads(screen, Meter::hot, empty, 4);
    assert(tile(ids) == 99);
    // to the right while braking: up and to the right
    screen.deliver(0, "{\"acceleration\":{\"lateral\":4.12,\"longitudinal\":-9.9}}", 100);
    screen.deliver(1, "{\"acceleratorPedal\":{\"position\":64}}", 100);
    screen.deliver(2, "{\"steeringWheel\":{\"angle\":-35.2,\"error\":0}}", 100);
    screen.select(SportData(), ids);
    const char* const texts[] = {"Lateral", "Longitudinal", "Throttle", "Steering", "0.42", "1.01", "64", "35",
        "g", "g", "%", "\xB0", "-", "0.42", "", "-", "", "", "1.01", ""};
    reads(screen, 0, texts, Meter::words);
    // 67 degrees: the first two arcs glow, the opposite ones stay dark
    assert(ids[1] == 55001 + 10 + 5 && ids[2] == 55001 + 20 + 10 - 3 && ids[4] == 55001 + 60 && ids[5] == 55001 + 80);
    assert(tile(ids) == 7 - 5);
    screen.expire(1601);
    screen.select(SportData(), ids);
    reads(screen, Meter::values, none, 4);
    assert(tile(ids) == 99 && ids[28] == Meter::lines);
}

static void edges() {
    // no pull may leave the 21 tiles, whatever its direction and strength
    for (int x = -2000; x <= 2000; x += 40) {
        for (int y = -2000; y <= 2000; y += 40) {
            unsigned ids[pull::tiles + 1];
            ids[pull::tiles] = 7;
            pull::point(ids, 100, x, y, true);
            unsigned set = 0;
            for (unsigned i = 0; i < pull::tiles; ++i) {
                set += ids[i] != 100;
                assert(ids[i] >= 100 && ids[i] <= 100 + pull::tile * pull::tile);
            }
            assert(set == 1 && ids[pull::tiles] == 7);
            for (unsigned i = 0; i < pull::arcs; ++i) assert(pull::arc(i, x, y, true) < pull::arc_states);
        }
    }
    unsigned ids[pull::tiles];
    pull::point(ids, 100, 0, 0, true);
    assert(ids[10] == 101 + 8 * pull::tile + 8);
}

int main() {
    shown();
    edges();
    puts("Classic G-Force passed");
}
