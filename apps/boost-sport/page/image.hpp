// SPDX-License-Identifier: GPL-3.0-only
// Classic Image copies its bytes into a 24-byte BufferStream
#ifndef APPS_BOOST_SPORT_PAGE_IMAGE_HPP
#define APPS_BOOST_SPORT_PAGE_IMAGE_HPP
#include "platform/idrive/idrive_framework.hpp"
#include "apps/boost-sport/exchange/exchange.h"
#include "apps/boost-sport/page/session.hpp"
#include "platform/idrive/image.hpp"

namespace sport_page {
extern void registerAction(bmw::PluginApp*, unsigned, const bmw::FocusHandler&)
    __asm__("_ZN3bmw9PluginApp10addHandlerEjRKNS_8DelegateIbRKNS_6ParcelEvvvEE");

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
