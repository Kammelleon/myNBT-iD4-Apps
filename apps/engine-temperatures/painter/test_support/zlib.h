// SPDX-License-Identifier: GPL-3.0-only
// declarations used by the host renderer test with the system zlib runtime
#ifndef TEMPERATURES_TEST_ZLIB_H
#define TEMPERATURES_TEST_ZLIB_H
extern "C" {
typedef unsigned long uLongf;
unsigned long crc32(unsigned long crc, const unsigned char* data, unsigned size);
int compress2(unsigned char* out, uLongf* size, const unsigned char* data, uLongf length, int level);
int uncompress(unsigned char* out, uLongf* size, const unsigned char* data, uLongf length);
}
enum { Z_BEST_SPEED = 1, Z_BEST_COMPRESSION = 9, Z_OK = 0, Z_BUF_ERROR = -5 };
#endif
