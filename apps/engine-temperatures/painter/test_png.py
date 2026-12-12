# SPDX-License-Identifier: GPL-3.0-only
# verify the RGBA previews, the hidden third row, and the optional timer
from pathlib import Path
import struct
import zlib


def read(path):
    with open(str(path), 'rb') as stream:
        png = stream.read()
    assert 57 < len(png) < 128 * 1024
    assert png[:8] == b"\x89PNG\r\n\x1a\n"
    position = 8
    for kind in (b"IHDR", b"IDAT", b"IEND"):
        size, tag = struct.unpack_from(">I4s", png, position)
        assert tag == kind
        data = png[position + 8:position + 8 + size]
        crc, = struct.unpack_from(">I", png, position + 8 + size)
        assert crc == zlib.crc32(tag + data)
        position += size + 12
        if tag == b"IHDR":
            assert struct.unpack(">IIBBBBB", data) == (1024, 374, 8, 6, 0, 0, 0)
        if tag == b"IDAT":
            pixels = zlib.decompress(data)
    assert position == len(png)
    stride = 4097
    assert len(pixels) == stride * 374
    assert not any(pixels[::stride])
    return [[bool(alpha) for alpha in pixels[y * stride + 4:(y + 1) * stride:4]] for y in range(374)]


def check():
    variants = ("", "-cold", "-hot", "-unavailable", "-transmission")
    for suffix in variants:
        image = read(Path("out") / "engine-temperatures{}.png".format(suffix))
        assert any(map(any, image[:109]))
        assert any(map(any, image[109:218]))
        assert any(map(any, image[218:327])) == (suffix == "-transmission")
        assert any(map(any, image[342:366])) == (suffix != "-unavailable")


if __name__ == "__main__":
    check()
