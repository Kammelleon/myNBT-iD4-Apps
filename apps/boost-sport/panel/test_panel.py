# SPDX-License-Identifier: GPL-3.0-only
# host checks for the Sport PNG encoder, validity masks and gauge geometry
import ctypes as ct
from io import BytesIO
import os
from pathlib import Path
import subprocess
import sys
import tempfile

sys.dont_write_bytecode = True

from PIL import Image
from layout import generate
from temperature import LEFT, WIDTH, MAX_C

MODULE = Path(__file__).resolve().parent
SAMPLE = (2811, 96, 432, 87, 99, 31)


class SportData(ct.Structure):
    _fields_ = [(name, ct.c_int) for name in ("rpm", "kmh", "nm", "coolant", "oil")] + [("valid", ct.c_uint)]


def compile_host(folder):
    generate(folder, 1024, 374)
    section = ".rdata" if os.name == "nt" else ".rodata"
    asm = f'.section {section}\n.globl sport_panel_art\nsport_panel_art:\n.incbin "art.bin"\n'
    if os.name != "nt":
        asm += '.section .note.GNU-stack,"",@progbits\n'
    (folder / "art.S").write_text(asm, encoding="ascii")
    cmd = [os.getenv("CC", "cc"), "-std=c99", "-O2", "-fPIC", "-Wall", "-Wextra", "-Werror",
           "-I", MODULE.parents[2], "-I", folder, MODULE / "panel.c", "art.S", "-shared", "-o", "panel.so",
           os.getenv("PANEL_HOST_ZLIB", "-lz")]
    subprocess.run(cmd, cwd=folder, check=True)
    subprocess.run([sys.executable, "-B", __file__, folder / "panel.so"], check=True)


def check_images(encode):
    def image(data):
        frame = Image.open(BytesIO(encode(data)))
        frame.load()
        assert frame.size == (1024, 374) and frame.mode == "RGBA"
        assert not frame.getpixel((0, 0))[3]
        return frame

    missing = image((0,) * 6)
    normal = image(SAMPLE)
    boxes = [(6, 115, 725, 155), (480, 31, 718, 102), (6, 307, 725, 347), (759, 0, 1100, 190),
             (759, 198, 1100, 390)]
    boxes = [tuple(round(v * (1024 / 1100 if i % 2 == 0 else 374 / 390)) for i, v in enumerate(box))
             for box in boxes]
    for bit, box in enumerate(boxes):
        assert normal.crop(box).tobytes() != missing.crop(box).tobytes(), bit
    for mask in range(32):
        current = image((*SAMPLE[:5], mask))
        for bit, box in enumerate(boxes):
            expected = normal if mask & (1 << bit) else missing
            assert current.crop(box).tobytes() == expected.crop(box).tobytes(), (mask, bit)
    for temp_c in (-40, 0, 79, 80, 90, 109, 117, 125, 140, 150, 158, 160, 200):
        current = image((5000, 120, 640, temp_c, temp_c, 31))
        width = round(WIDTH * 1024 / 1100)
        x = round(LEFT * 1024 / 1100) + 1 + round((width - 3) * min(MAX_C, max(temp_c, 0)) / MAX_C)
        for y in (129, 316):
            assert current.getpixel((x, y)) == (255,) * 4
            assert missing.getpixel((x, y)) != (255,) * 4
    assert image(SAMPLE).tobytes() == normal.tobytes()


def check_scales(set_scales, encode):
    initial = encode(SAMPLE)
    assert set_scales(8000, 600) == 1 and initial == encode(SAMPLE)
    labels = set()
    sizes = []

    def frame(rpm, nm):
        png = encode((rpm, 188, nm, 117, 158, 31))
        assert 0 < len(png) <= 128 * 1024
        sizes.append(len(png))
        return Image.open(BytesIO(png))

    for rpm in (6000, 7000, 8000, 9000):
        for nm in (500, 600, 640, 700, 750, 800, 900, 1000):
            assert set_scales(rpm, nm) == 1
            top = frame(rpm, nm)
            above = frame(rpm + 1, nm + 1)
            half = frame(rpm // 2, nm // 2)
            labels.add((top.crop((0, 151, 678, 175)).tobytes(), top.crop((0, 341, 678, 365)).tobytes()))
            for y in (110, 294):
                box = (7, y, 668, y + 38)
                assert above.crop(box).tobytes() == top.crop(box).tobytes()
                assert half.crop(box).tobytes() != top.crop(box).tobytes()
            for box in ((20, 15, 299, 100), (10, 205, 190, 272)):
                assert above.crop(box).tobytes() != top.crop(box).tobytes()
    assert len(labels) == 32
    last = encode(SAMPLE)
    for args in ((0, 600), (8000, 0), (8500, 600), (8000, 830), (0xffffffff, 0xffffffff)):
        assert set_scales(*args) == 0 and last == encode(SAMPLE)
    assert set_scales(8000, 600) == 1 and initial == encode(SAMPLE)
    print("Sport scales: 32 combinations, PNG bytes", min(sizes), max(sizes))


def run(path):
    if os.name == "nt" and os.getenv("PANEL_HOST_ZLIB"):
        dll_dir = os.add_dll_directory(str(Path(os.environ["PANEL_HOST_ZLIB"]).resolve().parent))
    panel = ct.CDLL(path)
    panel.sport_scales.argtypes = [ct.c_uint, ct.c_uint]
    panel.sport_scales.restype = ct.c_int
    draw = panel.sport_png
    draw.argtypes = [ct.POINTER(SportData), ct.c_void_p, ct.c_uint]
    draw.restype = ct.c_int
    dst = ct.create_string_buffer(128 * 1024)

    def encode(values, capacity=len(dst)):
        n = draw(ct.byref(SportData(*values)), dst, capacity)
        assert 0 <= n <= capacity
        return dst[:n]

    assert not draw(None, dst, len(dst)) and not draw(ct.byref(SportData(*SAMPLE)), None, len(dst))
    png = encode(SAMPLE)
    assert not encode(SAMPLE, 57) and not encode(SAMPLE, len(png) - 1)
    assert encode(SAMPLE, len(png)) == png
    assert encode((*([-2**31] * 5), 31)) == encode((0,) * 6)
    check_images(encode)
    check_scales(panel.sport_scales, encode)
    if os.name == "nt" and os.getenv("PANEL_HOST_ZLIB"):
        dll_dir.close()
    print("Sport panel: PNG checks passed")


if __name__ == "__main__":
    if len(sys.argv) > 1:
        run(sys.argv[1])
    else:
        with tempfile.TemporaryDirectory() as output:
            compile_host(Path(output))
