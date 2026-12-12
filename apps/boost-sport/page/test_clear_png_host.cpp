// SPDX-License-Identifier: GPL-3.0-only
// validate the clear image and pass its bytes to the host decoder
#include "apps/boost-sport/page/clear_png.hpp"
#include "apps/boost-sport/page/image.hpp"
#include <assert.h>

int main() {
    using namespace sport_page;
    assert(validPng(clear_png, sizeof clear_png));
    assert(fwrite(clear_png, 1, sizeof clear_png, stdout) == sizeof clear_png);
}
