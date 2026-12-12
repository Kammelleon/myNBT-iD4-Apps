# SPDX-License-Identifier: GPL-3.0-only
# pack temperature art and emit its bounds for the native painter
import os
import struct
import zlib

WIDTH, HEIGHT = 1024, 374
LEFT, BAR_WIDTH, BAR_HEIGHT, TILT = 44, 936, 22, 12
ROW_STEP = 109


def pack(folder, assets, widths):
    data = bytearray()
    lines = ["// SPDX-License-Identifier: GPL-3.0-only", "// generated temperature artwork bounds"]
    header = b"IHDR" + struct.pack(">IIBBBBB", WIDTH, HEIGHT, 8, 6, 0, 0, 0)
    header = b"\x89PNG\r\n\x1a\n" + struct.pack(">I", 13) + header + struct.pack(">I", zlib.crc32(header))
    lines += ["static const unsigned char png_header[] = {"]
    lines += ["    " + ", ".join(map(str, header[i:i + 12])) + "," for i in range(0, len(header), 12)]
    lines += ["};", "enum {{ row_step = {} }};".format(ROW_STEP)]

    def add(name, x, y, images, count=1):
        offset = len(data)
        for image in images:
            width, height = image.size
            data.extend(image.tobytes())
        lines.append("static const Slot {} = {{{}, {}, {}, {}, {}, {}}};".format(name, offset, x, y, width, height, count))

    for name, x, y, images, count in assets:
        add(name, x, y, images, count)
    lines.append("static const unsigned char advances[] = {")
    lines.extend("    " + ", ".join(map(str, widths[i:i + 16])) + "," for i in range(0, len(widths), 16))
    lines.append("};")
    lines += ["enum {{ art_pixels = {} }};".format(len(data))]
    compressed = zlib.compress(data, 9)
    lines += ['extern "C" const unsigned char temperature_art[{}];'.format(len(compressed))]
    target = folder / "apps/engine-temperatures/painter"
    os.makedirs(str(target), exist_ok=True)
    with open(str(target / "layout.hpp"), "w", encoding="ascii") as output:
        output.write("\n".join(lines) + "\n")
    with open(str(folder / "art.bin"), "wb") as output:
        output.write(compressed)
    with open(str(folder / "art.S"), "w", encoding="ascii") as output:
        output.write('// SPDX-License-Identifier: GPL-3.0-only\n// compressed temperature artwork\n'
                     '.section .rodata\n.balign 4\n.globl temperature_art\ntemperature_art:\n.incbin "art.bin"\n')
