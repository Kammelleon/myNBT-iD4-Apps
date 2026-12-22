# SPDX-License-Identifier: GPL-3.0-only
# verify installed images, default models and both Classic layouts
from pathlib import Path
import sys

from PIL import Image, ImageChops, ImageFilter

ROOT = Path(__file__).resolve().parents[3]
sys.path[:0] = [str(ROOT / "platform/sport-page/panel"), str(ROOT / "tools/build"), str(Path(__file__).parents[1])]
from panel_preview import blades, previews
from panel_checks import page_models
from dial import BLADES, Dial
from layout_check import position
from slanted import FINE

LAYOUTS = (("0", 31, 55000, 344, 18, (112, 568)), ("1", 61, 55120, 250, 62, (3, 263)))
EMPTY = {}
for _, first, base, *_ in LAYOUTS:
    EMPTY.update({first: base, first+1: base+2})
    for start in (first+2, first+10):
        blades(EMPTY, start, base+4, 8, 0)
    EMPTY.update({first+i: base+79 for i in range(18, 30)})
    EMPTY[first+22], EMPTY[first+28] = base+78, base+100


def check_blades(images, shape, base):
    for sector in range(shape.sectors):
        left, top, right, bottom = shape.box(sector)
        for state in range(BLADES+2):
            tile = images[base + sector*(BLADES+2) + state]
            assert tile.size == (right-left, bottom-top)
            assert bool(tile.getbbox()) == bool(state)
            for i in range(BLADES):
                index = sector*BLADES+i
                x, y = (round(sum(axis) / (4*FINE)) for axis in zip(*shape.blade(index)))
                r, g, b, a = tile.getpixel((x-left, y-top))
                if i == state-1:
                    assert min(r, g, b, a) > 225
                elif i < state:
                    color = shape.color(index / (shape.count-1))
                    assert a > 230 and max(abs(p-q) for p, q in zip((r, g, b), color)) < 48
                else:
                    assert a < 160


def check_clearance(dial, images, base):
    ink = Image.new("L", (dial.size, dial.size))
    for sector in range(8):
        box = dial.box(sector)
        for state in range(1, 7):
            head = images[base+4+sector*8+state].getchannel("A")
            layer = Image.new("L", ink.size)
            layer.paste(head, box)
            ink = ImageChops.lighter(ink, layer)
    ink = ink.point(lambda a: 255 if a > 200 else 0).filter(ImageFilter.MaxFilter(5))
    for index in range(base, base+4):
        brightness = images[index].convert("L")
        backdrop = ImageChops.multiply(brightness, images[index].getchannel("A")).point(lambda v: 255 if v > 60 else 0)
        assert not ImageChops.multiply(ink, backdrop).getbbox(), base


def check_split_numbers(nodes, images):
    # four cells cover the widest values, including the sign and either decimal position
    for first, base, left in ((79, 55122, 263), (84, 55120, 3)):
        for unit in (0, 1):
            face = images[base+unit].getchannel("A").point(lambda a: 255 if a > 80 else 0)
            ink = Image.new("L", face.size)
            for i in range(4):
                node = nodes[first+i]
                x = position(node, "20", "1")-left-4
                y = position(node, "21", "1")-62-8
                for digit in range(10):
                    point = 1+unit
                    shift = 0 if first == 79 or i < point else 12 if i == point else 22
                    glyph = images[55188+shift+digit].getchannel("A")
                    layer = Image.new("L", face.size)
                    layer.paste(glyph, (x, y))
                    ink = ImageChops.lighter(ink, layer)
            ink = ink.point(lambda a: 255 if a > 80 else 0).filter(ImageFilter.MaxFilter(3))
            assert not ImageChops.multiply(face, ink).getbbox(), (first, unit)


def main():
    folder, nodes, images = page_models("page-gauges", EMPTY, set(range(31, 61)), set(range(61, 91)))
    assert set(images) == set(range(55000, 55112)) | set(range(55120, 55232))
    check_split_numbers(nodes, images)
    shown = EMPTY.copy()
    for layout, first, base, diameter, top, lefts in LAYOUTS:
        dial = Dial(diameter)
        check_blades(images, dial, base+4)
        check_clearance(dial, images, base)
        assert len({images[base+i].tobytes() for i in range(4)}) == 4
        glyphs = [images[base+i] for i in range(68, 112)]
        assert len({g.size for g in glyphs}) == 1 and not glyphs[11].getbbox()
        for i, left in enumerate(lefts):
            assert position(nodes[first+i], "20", layout) == left+4
            assert position(nodes[first+i], "21", layout) == top+8
            start = first+2+8*i
            blades(shown, start, base+4, 8, 31)
            for j in range(8):
                assert position(nodes[start+j], "20", layout) == left+4+dial.box(j)[0]
                assert position(nodes[start+j], "21", layout) == top+8+dial.box(j)[1]
        shown.update({first+18: base+106, first+20: base+101, first+22: base+70,
                      first+27: base+81, first+28: base+92, first+29: base+98})
    previews(folder, nodes, images, shown)
    print("Both dial layouts passed")


if __name__ == "__main__":
    main()
