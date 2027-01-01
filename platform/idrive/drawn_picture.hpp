// SPDX-License-Identifier: GPL-3.0-only
// hands iDrive a PNG that the page made itself; send few, each takes a picture number that iDrive never gives back
#ifndef PLATFORM_IDRIVE_DRAWN_PICTURE_HPP
#define PLATFORM_IDRIVE_DRAWN_PICTURE_HPP
#include "platform/idrive/idrive_framework.hpp"

namespace bmw {
class BufferStream {
public:
    ~BufferStream();
    const void* getBuffer() const;
private:
    unsigned words_[6];
};
class Image {
public:
    Image(const unsigned char* png, unsigned bytes);
    const BufferStream& getImageStream() const;
private:
    BasicString<char> filename_;
    BufferStream stream_;
    bool loaded_;
};
#ifdef __QNXNTO__
typedef char ImageSize[sizeof(Image) == 32 && sizeof(BufferStream) == 24 ? 1 : -1];
#endif
}

namespace drawn_picture {
// PluginApp::updateModel(unsigned, const Image&)
extern bool install(bmw::PluginApp*, unsigned, const bmw::Image&)
    __asm__("_ZN3bmw9PluginApp11updateModelEjRKNS_5ImageE");

inline bool show(bmw::PluginApp& page, unsigned model, const unsigned char* png, unsigned bytes) {
    const bmw::Image image(png, bytes);
    return image.getImageStream().getBuffer() && install(&page, model, image);
}
}
#endif
