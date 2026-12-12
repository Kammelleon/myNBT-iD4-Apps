// SPDX-License-Identifier: GPL-3.0-only
// Classic Image copies its bytes into a 24-byte BufferStream
#ifndef APPS_BOOST_SPORT_PAGE_IMAGE_HPP
#define APPS_BOOST_SPORT_PAGE_IMAGE_HPP
#include "platform/idrive/idrive_framework.hpp"
#include "apps/boost-sport/exchange/exchange.h"
#include "apps/boost-sport/page/session.hpp"
#include <string.h>

namespace bmw {
class BufferStream {
    unsigned words_[6];
public:
    ~BufferStream();
    const void* getBuffer() const;
    unsigned cursor() const { return words_[2]; }
};
class Image {
    BasicString<char> filename_;
    BufferStream stream_;
    bool loaded_;
public:
    Image(const unsigned char*, unsigned);
    const BufferStream& getImageStream() const;
};
typedef char ImageSize[sizeof(Image) == 32 && sizeof(BufferStream) == 24 ? 1 : -1];
}

namespace sport_page {
extern bool installImage(bmw::PluginApp*, unsigned, const bmw::Image&)
    __asm__("_ZN3bmw9PluginApp11updateModelEjRKNS_5ImageE");
extern void registerAction(bmw::PluginApp*, unsigned, const bmw::FocusHandler&)
    __asm__("_ZN3bmw9PluginApp10addHandlerEjRKNS_8DelegateIbRKNS_6ParcelEvvvEE");

inline bool show(bmw::PluginApp* page, const unsigned char* png, unsigned count) {
    bmw::Image image(png, count);
    const bmw::BufferStream& stream = image.getImageStream();
    return stream.cursor() == count && stream.getBuffer() && installImage(page, 31, image);
}

// A transparent pixel clears cached readings on blur or failure.
inline void clearImage(bmw::PluginApp* page) {
    static const unsigned char empty[] = {
        137, 80, 78, 71, 13, 10, 26, 10, 0, 0, 0, 13, 73, 72, 68, 82, 0, 0, 0, 1, 0, 0, 0, 1, 8, 6, 0, 0, 0,
        31, 21, 196, 137, 0, 0, 0, 13, 73, 68, 65, 84, 120, 156, 99, 96, 96, 96, 96, 0, 0, 0, 5, 0, 1,
        165, 246, 69, 64, 0, 0, 0, 0, 73, 69, 78, 68, 174, 66, 96, 130
    };
    if (!show(page, empty, sizeof empty)) note("image clear failed");
}

inline unsigned bigEndian(const unsigned char* s) {
    return (unsigned(s[0]) << 24) | (unsigned(s[1]) << 16) | (unsigned(s[2]) << 8) | s[3];
}

inline bool validPng(const unsigned char* png, unsigned size) {
    return size >= 57 && size <= max_bytes && !memcmp(png, "\211PNG\r\n\032\n\0\0\0\rIHDR", 16)
        && bigEndian(png + 16) == panel_width && bigEndian(png + 20) == panel_height
        && png[24] == 8 && png[25] == 6 && !memcmp(png + size - 8, "IEND\256B\140\202", 8);
}

inline int receiveImage(Response& h, unsigned char* png, unsigned generation, unsigned last, uint64_t now) {
    const int fd = open_record(RAM3_SPORT_FRAME);
    if (fd < 0) return 0;
    int result = 0;
    if (read(fd, &h, sizeof h) == sizeof h && h.owner == unsigned(getpid()) && h.generation == generation
        && recent(now, h.stamp, 1400) && h.sequence) {
        if (h.sequence == last) result = 1;
        else if (h.bytes <= max_bytes && read(fd, png, h.bytes) == (ssize_t)h.bytes
                 && validPng(png, h.bytes) && digest(png, h.bytes) == h.checksum) result = 2;
        else result = -1;
    }
    close(fd);
    return result;
}
}
#endif
