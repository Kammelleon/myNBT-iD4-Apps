// SPDX-License-Identifier: GPL-3.0-only
// the QR code's first bytes, PNG chunks and longest text; with an argument it writes that text's code.png for a reader
#include "apps/car-wifi/page/code_picture.hpp"
#include <assert.h>
#include <stdio.h>
#include <string>

using namespace car_wifi;

static unsigned number(const unsigned char* at) { return at[0] << 24 | at[1] << 16 | at[2] << 8 | at[3]; }
static unsigned crc(const unsigned char* data, unsigned size) {
    unsigned value = ~0u;
    while (size--) {
        value ^= *data++;
        for (int k = 0; k < 8; ++k) value = value >> 1 ^ (value & 1 ? 0xEDB88320u : 0);
    }
    return ~value;
}

int main(int count, char** arguments) {
    static CodePicture picture;
    if (count > 1) {
        const unsigned size = picture.make(arguments[1]);
        FILE* file = fopen("code.png", "wb");
        assert(size && file && fwrite(picture.png(), 1, size, file) == size && !fclose(file));
        return 0;
    }
    // four bits of mode, the length, the text and the filling
    QrWords words;
    assert(words.make("WIFI:T:WPA;S:A;P:b;;") && words.version == 2 && words.data == 34 && words.all == 44);
    assert(words.words[0] == 0x41 && words.words[1] == 0x45 && words.words[22] == 0xEC && words.words[23] == 0x11);

    for (unsigned length = 1; length <= 106; ++length) {
        const unsigned size = picture.make(std::string(length, 'x').c_str());
        const unsigned char* png = picture.png();
        assert(size > 1000 && !memcmp(png, "\x89PNG\r\n\x1a\n", 8));
        unsigned at = 8, chunks = 0;
        for (; at < size; ++chunks) {
            const unsigned data = number(png + at);
            assert(at + data + 12 <= size && number(png + at + 8 + data) == crc(png + at + 4, data + 4));
            at += data + 12;
        }
        assert(at == size && chunks == 3);
    }
    assert(!picture.make(std::string(107, 'x').c_str()));
    puts("QR code: every length up to 106 characters");
}
