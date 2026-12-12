# SPDX-License-Identifier: GPL-3.0-only
# decode and check the clear image emitted by the host validator
import struct
import subprocess
import sys
import zlib


def main():
    png = subprocess.check_output([sys.argv[1]])
    assert png[:8] == b"\x89PNG\r\n\x1a\n"
    offset = 8
    chunks = []
    while offset < len(png):
        size, kind = struct.unpack_from(">I4s", png, offset)
        end = offset + 8 + size
        crc, = struct.unpack_from(">I", png, end)
        assert crc == zlib.crc32(png[offset + 4:end])
        chunks.append((kind, png[offset + 8:end]))
        offset = end + 4
    assert [kind for kind, _ in chunks] == [b"IHDR", b"IDAT", b"IEND"]
    width, height, depth, colour, compression, filtering, interlace = struct.unpack(">IIBBBBB", chunks[0][1])
    assert (width, height, depth, colour, compression, filtering, interlace) == (1024, 374, 8, 6, 0, 0, 0)
    rows = zlib.decompress(chunks[1][1])
    # zero filter bytes and zero rgba bytes give fully transparent rows
    assert rows == bytes(height * (1 + width * 4))
    print("PASS 1024 x 374 clear PNG, 8-bit RGBA and all 382,976 pixels transparent")


if __name__ == "__main__":
    main()
