// SPDX-License-Identifier: GPL-3.0-only
// reserve the last image update in an iDrive session for a clear
#ifndef PLATFORM_IDRIVE_IMAGE_BUDGET_HPP
#define PLATFORM_IDRIVE_IMAGE_BUDGET_HPP
namespace idrive_picture {
enum { image_budget = 40000, final_clear = image_budget - 1 };

inline bool changed(unsigned bytes, unsigned crc, unsigned last_bytes, unsigned last_crc) {
    return bytes != last_bytes || crc != last_crc;
}
}
#endif
