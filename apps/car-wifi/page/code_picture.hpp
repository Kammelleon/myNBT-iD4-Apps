// SPDX-License-Identifier: GPL-3.0-only
// a QR code as a square RGBA PNG, black on white; rows repeat, so distances of one pixel and one row pack it well
#ifndef APPS_CAR_WIFI_PAGE_CODE_PICTURE_HPP
#define APPS_CAR_WIFI_PAGE_CODE_PICTURE_HPP
#include "apps/car-wifi/page/qr_code.hpp"

namespace car_wifi {
class CodePicture {
public:
    enum { side = 296, line = 1 + 4 * side, room = 40960 };
    // the size of the PNG, 0 when the text is too long for a code
    unsigned make(const char* text) {
        if (!code_.make(text)) return 0;
        size_ = bits_ = held_ = 0;
        a_ = 1;
        b_ = 0;
        static const unsigned char head[] = {137, 80, 78, 71, 13, 10, 26, 10, 0, 0, 0, 13, 'I', 'H', 'D', 'R',
            0, 0, side >> 8, side & 255, 0, 0, side >> 8, side & 255, 8, 6, 0, 0, 0};
        for (unsigned i = 0; i < sizeof head; ++i) byte(head[i]);
        number(crc(12));
        number(0);
        for (const char* name = "IDAT\x78\x01"; *name; ++name) byte(*name);
        put(3, 3);
        rows();
        literal(256);
        if (bits_) put(0, 8 - bits_);
        number(b_ << 16 | a_);
        const unsigned data = size_ - 41;
        for (int i = 0; i < 4; ++i) png_[33 + i] = data >> (24 - 8 * i);
        number(crc(37));
        number(0);
        for (const char* name = "IEND"; *name; ++name) byte(*name);
        number(crc(size_ - 4));
        return size_ <= room ? size_ : 0;
    }
    const unsigned char* png() const { return png_; }

private:
    void byte(unsigned value) {
        if (size_ < room) png_[size_] = value;
        ++size_;
    }
    void number(unsigned value) {
        for (int shift = 24; shift >= 0; shift -= 8) byte(value >> shift);
    }
    unsigned crc(unsigned from) const {
        unsigned value = ~0u;
        for (unsigned i = from; i < size_ && i < room; ++i) {
            value ^= png_[i];
            for (int k = 0; k < 8; ++k) value = value >> 1 ^ (value & 1 ? 0xEDB88320u : 0);
        }
        return ~value;
    }

    // deflate with its fixed codes: numbers start with their lowest bit, codes with their highest
    void put(unsigned value, unsigned count) {
        for (; count; --count, value >>= 1) {
            held_ |= (value & 1) << bits_;
            if (++bits_ < 8) continue;
            byte(held_);
            held_ = bits_ = 0;
        }
    }
    void code(unsigned value, unsigned count) {
        while (count--) put(value >> count & 1, 1);
    }
    void literal(unsigned value) {
        if (value < 144) code(0x30 + value, 8);
        else if (value < 256) code(0x190 + value - 144, 9);
        else if (value < 280) code(value - 256, 7);
        else code(0xC0 + value - 280, 8);
    }
    // repeats what stands one pixel or one row before; the lengths 3 to 10 and 258 need no further bits
    void repeat(unsigned count, bool row) {
        while (count) {
            const unsigned part = count == 258 || count > 260 ? 258 : count <= 10 ? count : count > 12 ? 10 : count - 3;
            literal(part == 258 ? 285 : 254 + part);
            code(row ? 20 : 3, 5);
            if (row) put(line - 1025, 9);
            count -= part;
        }
    }

    bool dark(int x, int y) const {
        const int wide = side / (code_.size() + 8), edge = (side - wide * code_.size()) / 2;
        return x >= edge && y >= edge && x < side - edge && y < side - edge && (x - edge) / wide < code_.size()
            && (y - edge) / wide < code_.size() && code_.dark((x - edge) / wide, (y - edge) / wide);
    }
    bool same(int y) const {
        for (int x = 0; x < side; ++x)
            if (dark(x, y) != dark(x, y - 1)) return false;
        return true;
    }
    void rows() {
        for (int y = 0; y < side; ++y) {
            sum(0);
            for (int x = 0; x < side; ++x)
                for (int k = 0; k < 4; ++k) sum(k < 3 && dark(x, y) ? 0 : 255);
            y && same(y) ? repeat(line, true) : row(y);
        }
    }
    void row(int y) {
        literal(0);
        for (int x = 0, end; x < side; x = end) {
            const bool on = dark(x, y);
            for (end = x + 1; end < side && dark(end, y) == on; ++end) {}
            for (int k = 0; k < 4; ++k) literal(k < 3 && on ? 0 : 255);
            repeat(4 * (end - x - 1), false);
        }
    }
    void sum(unsigned value) {
        a_ = (a_ + value) % 65521;
        b_ = (b_ + a_) % 65521;
    }

    QrCode code_;
    unsigned size_, bits_, held_, a_, b_;
    unsigned char png_[room];
};
}
#endif
