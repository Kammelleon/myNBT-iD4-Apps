// SPDX-License-Identifier: GPL-3.0-only
// the squares of a QR code of versions 1 to 5, level L, always with mask 0: a reader takes any mask
#ifndef APPS_CAR_WIFI_PAGE_QR_CODE_HPP
#define APPS_CAR_WIFI_PAGE_QR_CODE_HPP
#include "apps/car-wifi/page/qr_words.hpp"

namespace car_wifi {
class QrCode {
public:
    enum { max_size = 37 };
    bool make(const char* text) {
        QrWords bytes;
        if (!bytes.make(text)) return false;
        size_ = 17 + 4 * bytes.version;
        memset(cells_, 0, sizeof cells_);
        patterns(bytes.version);
        format();
        fill(bytes);
        return true;
    }
    int size() const { return size_; }
    bool dark(int x, int y) const { return cells_[y][x] & 1; }

private:
    enum { taken = 2 };
    void set(int x, int y, bool on) {
        if (unsigned(x) < unsigned(size_) && unsigned(y) < unsigned(size_)) cells_[y][x] = taken | (on ? 1 : 0);
    }
    static int away(int a) { return a < 0 ? -a : a; }

    // rings around a middle: a finder with its white border, or the small square of versions 2 to 5
    void rings(int cx, int cy, int radius) {
        for (int y = -radius; y <= radius; ++y)
            for (int x = -radius; x <= radius; ++x) {
                const int ring = away(x) > away(y) ? away(x) : away(y);
                set(cx + x, cy + y, radius == 4 ? ring != 2 && ring != 4 : ring != 1);
            }
    }

    void patterns(unsigned version) {
        for (int i = 0; i < size_; ++i) {
            set(6, i, i % 2 == 0);
            set(i, 6, i % 2 == 0);
        }
        rings(3, 3, 4);
        rings(size_ - 4, 3, 4);
        rings(3, size_ - 4, 4);
        if (version > 1) rings(size_ - 7, size_ - 7, 2);
    }

    // level L with mask 0, already with its check bits, twice
    void format() {
        const unsigned bits = 0x77C4;
        for (int i = 0; i < 15; ++i) {
            const bool on = bits >> i & 1;
            if (i < 8) set(size_ - 1 - i, 8, on);
            else set(8, size_ - 15 + i, on);
            if (i < 6) set(8, i, on);
            else if (i < 8) set(8, i + 1, on);
            else if (i == 8) set(7, 8, on);
            else set(14 - i, 8, on);
        }
        set(8, size_ - 8, true);
    }

    // in pairs of columns from the right, up and down in turn, around the upright line of dots
    void fill(const QrWords& bytes) {
        unsigned bit = 0;
        bool up = true;
        for (int right = size_ - 1; right > 0; right -= 2, up = !up) {
            if (right == 6) --right;
            for (int i = 0; i < 2 * size_; ++i) {
                const int x = right - i % 2, y = up ? size_ - 1 - i / 2 : i / 2;
                if (cells_[y][x] & taken) continue;
                const bool on = bit < 8 * bytes.all && bytes.words[bit / 8] >> (7 - bit % 8) & 1;
                ++bit;
                cells_[y][x] = on != ((x + y) % 2 == 0);
            }
        }
    }

    int size_;
    unsigned char cells_[max_size][max_size];
};
}
#endif
