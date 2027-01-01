// SPDX-License-Identifier: GPL-3.0-only
// the price: its file, the buttons with their limits, one write per row of presses and a write that fails
#include "apps/trip-cost/page/price.hpp"
#include <assert.h>

using cost::Price;

static void file(const char* text) {
    FILE* out = fopen("test-price", "w");
    assert(out && fputs(text, out) >= 0 && fclose(out) == 0);
}

static int loaded(const char* text) {
    file(text);
    Price price;
    price.load("test-price");
    return price.cents();
}

static bool keep(Price& price) { return price.keep(".", "test-price", "test-price.tmp"); }

int main() {
    assert(loaded("145\n") == 145 && loaded("145") == 145 && loaded("50\n") == 50 && loaded("300\n") == 300);
    const char* const bad[] = {"", "x", "49\n", "301\n", "1.45\n", "1450\n", "-145\n"};
    for (unsigned i = 0; i < sizeof bad / sizeof *bad; ++i) assert(!loaded(bad[i]));

    // without a price the first press of either button gives the usual one
    Price price;
    price.load("no-such-file");
    assert(!price.known() && !price.due(9000));
    price.press(-1, 1000);
    assert(price.known() && price.cents() == 150);
    price.press(1, 1300);
    price.press(1, 1400);
    assert(price.cents() == 152 && !price.due(1899) && price.due(1900));

    // a new visit before the write keeps the presses
    file("145\n");
    price.load("test-price");
    assert(price.cents() == 152 && price.due(5000) && keep(price) && !price.due(9000));
    Price next;
    next.load("test-price");
    assert(next.cents() == 152);

    next.press(1, 100);
    next.press(-1, 200);
    assert(!next.due(9000));
    next.press(1, 300);
    assert(!next.keep(".", "no-such-folder/price", "no-such-folder/price.tmp"));
    assert(next.cents() == 152 && !next.due(9000));

    file("300\n");
    Price top;
    top.load("test-price");
    top.press(1, 0);
    assert(top.cents() == 300);
    file("50\n");
    top.load("test-price");
    top.press(-1, 0);
    assert(top.cents() == 50);
    remove("test-price");
    puts("Fuel price passed");
}
