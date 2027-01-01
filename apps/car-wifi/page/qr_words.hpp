// SPDX-License-Identifier: GPL-3.0-only
// the bytes of a QR code: a text in byte mode with the Reed-Solomon bytes of error correction level L (ISO/IEC 18004)
#ifndef APPS_CAR_WIFI_PAGE_QR_WORDS_HPP
#define APPS_CAR_WIFI_PAGE_QR_WORDS_HPP
#include <string.h>

namespace car_wifi {
// versions 1 to 5 have a single block, which is enough for a Wi-Fi's name and password
struct QrWords {
    enum { versions = 5, max_words = 134 };
    unsigned version, data, all;
    unsigned char words[max_words];

    // false for a text that needs a larger code
    bool make(const char* text) {
        static const unsigned char room[versions] = {19, 34, 55, 80, 108}, check[versions] = {7, 10, 15, 20, 26};
        const unsigned length = strlen(text);
        for (version = 1; version <= versions && length + 2 > room[version - 1]; ++version) {}
        if (version > versions) return false;
        data = room[version - 1];
        all = data + check[version - 1];
        // four bits of mode, eight of length, the text and four zero bits
        words[0] = 0x40 | length >> 4;
        for (unsigned i = 0; i <= length; ++i)
            words[i + 1] = (i ? text[i - 1] & 15 : length & 15) << 4 | (i < length ? (text[i] & 255) >> 4 : 0);
        for (unsigned i = length + 2; i < data; ++i) words[i] = (i - length) & 1 ? 0x11 : 0xEC;
        correct(all - data);
        return true;
    }

private:
    static unsigned times(unsigned a, unsigned b) {
        unsigned product = 0;
        for (; b; b >>= 1, a = a << 1 ^ (a & 128 ? 0x11D : 0))
            if (b & 1) product ^= a;
        return product;
    }

    // the remainder of the text divided by the product of (x - 2^i)
    void correct(unsigned count) {
        unsigned char divisor[26] = {}, *rest = words + data;
        divisor[count - 1] = 1;
        for (unsigned i = 0, root = 1; i < count; ++i, root = times(root, 2))
            for (unsigned j = 0; j < count; ++j)
                divisor[j] = times(divisor[j], root) ^ (j + 1 < count ? divisor[j + 1] : 0);
        memset(rest, 0, count);
        for (unsigned i = 0; i < data; ++i) {
            const unsigned factor = words[i] ^ rest[0];
            memmove(rest, rest + 1, count - 1);
            rest[count - 1] = 0;
            for (unsigned j = 0; j < count; ++j) rest[j] ^= times(divisor[j], factor);
        }
    }
};
}
#endif
