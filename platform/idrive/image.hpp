// SPDX-License-Identifier: GPL-3.0-only
// submit and validate Classic dynamic image models
#ifndef PLATFORM_IDRIVE_IMAGE_HPP
#define PLATFORM_IDRIVE_IMAGE_HPP
#include "platform/idrive/idrive_framework.hpp"
#include "platform/picture/picture.hpp"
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
#ifdef __QNXNTO__
typedef char ImageSize[sizeof(Image) == 32 && sizeof(BufferStream) == 24 ? 1 : -1];
#endif
}

namespace sport_page {
extern bool installImage(bmw::PluginApp*, unsigned, const bmw::Image&)
    __asm__("_ZN3bmw9PluginApp11updateModelEjRKNS_5ImageE");
inline bool show(bmw::PluginApp* page, const unsigned char* png, unsigned count, unsigned& calls) {
    bmw::Image image(png, count);
    const bmw::BufferStream& stream = image.getImageStream();
    if (stream.cursor() != count || !stream.getBuffer()) return false;
    ++calls;
    return installImage(page, 31, image);
}

inline unsigned bigEndian(const unsigned char* s) {
    return (unsigned(s[0]) << 24) | (unsigned(s[1]) << 16) | (unsigned(s[2]) << 8) | s[3];
}

inline bool validPng(const unsigned char* png, unsigned size) {
    return size >= 57 && size <= max_bytes && !memcmp(png, "\211PNG\r\n\032\n\0\0\0\rIHDR", 16)
        && bigEndian(png + 16) == panel_width && bigEndian(png + 20) == panel_height
        && png[24] == 8 && png[25] == 6 && !memcmp(png + size - 8, "IEND\256B\140\202", 8);
}

}
#endif
