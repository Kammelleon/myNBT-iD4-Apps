# SPDX-License-Identifier: GPL-3.0-only
# where the images of the My BMW page go, in the full layout and in split screen
# usage: python layout.py   writes the ids the page uses to page/images.hpp
import math
from pathlib import Path
import sys
import xml.etree.ElementTree as ET

from PIL import Image

ROOT = Path(__file__).resolve().parents[3]
if __name__ == "__main__":
    sys.path[:0] = [str(ROOT / "platform/sport-page/panel"), str(ROOT / "tools/build")]

from diesel import pack_diesel
from imperial import pack_imperial, place_imperial
from art import PRESSURE_FULL, WATER_HIGH, WATER_LOW, pitch, pressure_targets
from images import CABIN, CABIN_HIGH, CABIN_LOW, FUEL, FUEL_END, USE, USE_SPLIT, BATTERY, VOLTS_HIGH, VOLTS_LOW, pack
from sport_panel import Panel as SportPanel

IDS = ROOT / "apps/my-dash/page/images.hpp"


def stepped(image):
    image, clear = image.convert("RGBA"), Image.new("RGBA", image.size)
    edge = image.getchannel("A").point([round(a / 51) * 51 for a in range(256)])
    image.putalpha(edge)
    return Image.composite(image, clear, edge.point(lambda a: 255 if a else 0))


class Page(SportPanel):
    def __init__(self):
        super().__init__(ROOT / "apps/my-dash/page/template.xml")
        self.next, self.model, self.names = 55000, 31, [("FIRST_MODEL", 31)]

    def pack(self, name, images):
        images = list(images)
        self.add(self.next, images)
        self.names.append((name, self.next))
        setattr(self, name, self.next)
        self.next += len(images)

    # 32 colours, and in the long rows of numbers six steps of their soft edges, keep the images under the package limit
    def add(self, base, images):
        if len(images) >= 40:
            images = [stepped(im) for im in images]
        super().add(base, [im.quantize(32, method=Image.Quantize.FASTOCTREE, dither=Image.Dither.NONE)
                           for im in images])

    def put(self, name, *places):
        self.names.append((name, self.model))
        setattr(self, name, self.model)
        for image, x, y in places:
            self.place(self.model, image, round(x), round(y))
            self.model += 1

    # cells whose last digit ends at `right`, the text's baseline at y; the third one may carry a point
    def right(self, name, base, size, right, y, dotted=0, dot=0, cells=3):
        p = pitch(size)
        xs = [right - (i + 1) * p - (dot if i >= 2 else 0) for i in range(cells)]
        self.put(name, *((
            (dotted if i == 2 and dotted else base) + (10 if i == 0 else 11), x, y - size + 4)
            for i, x in enumerate(xs)))


    # a last digit that ends at `right` and the image with those before it
    def led(self, name, base, lead, size, right, y, dot):
        p, top = pitch(size), y - size + 4
        self.put(name, (base + 10, right - p, top), (lead + 30, right - 3 * p - dot, top))


def place(g):
    p18, pt = pitch(18), pitch(44) + 9
    g.put("M_BACKDROP", (g.BACKDROP, 0, 0))
    g.led("M_BOOST", g.WHITE70, g.LEAD70, 70, 134, 84, 14)
    g.put("M_BOOST_BAR", (g.BOOST_BAR, 270, 56))
    g.put("M_BOOST_MARK", (g.BOOST_MARK, 268, 51))
    g.led("M_BOOST_TARGET", g.GRAY22, g.LEAD22, 22, 1006, 32, 5)
    g.right("M_LAMBDA", g.WHITE32, 32, 666, 146, g.WHITE32_DOT, 7)
    g.put("M_PRESSURE", (g.PRESSURE_TENTHS + 100, 694 + 310 - 64, 118))
    for name, base_x in (("M_RAIL", 18), ("M_LAMBDA", 356), ("M_PRESSURE", 694)):
        g.put(name + "_BAR", (g.SLIM_BAR, base_x, 156))
        if name == "M_PRESSURE":  # with its number
            g.put("M_PRESSURE_MARK", (g.PRESSURE_TARGETS + PRESSURE_FULL + 1, base_x - 2, 126))
        else:
            g.put(name + "_MARK", (g.SLIM_MARK, base_x - 2, 151))
    # thousands and hundreds share the third cell
    for name, right, lead, base, size, y in (("M_RAIL", 328, g.LEAD32, g.WHITE32, 32, 118),
                                             ("M_RAIL_TARGET", 254, g.LEAD18, g.GRAY18, 18, 130)):
        p = pitch(size)
        g.put(name, (base + 10, right - p, y), (base + 11, right - 2 * p, y),
              (lead, right - 4 * p, y))
    g.put("M_LAMBDA_TARGET", (g.LAMBDA_TARGETS + 91, 596 - 48, 130))
    for i, name in enumerate(("OIL", "COOLANT", "GEARBOX")):
        x = 18 + i * 338
        g.right("M_" + name, g.WHITE44, 44, x + 288, 246)
        g.put(f"M_{name}_BAR", (getattr(g, name + "_BAR"), x, 256))
    y = 312
    g.put("M_CHARGE", (g.CABINS + CABIN_HIGH - CABIN_LOW + 1, 18, y))
    g.put("M_CABIN", (g.CABINS + CABIN_HIGH - CABIN_LOW + 1, CABIN, y))
    g.put("M_USE", *((g.TENTHS + (20 if i == 0 else 21), USE + i * pt, y) for i in range(3)))
    g.put("M_USE_UNIT", (g.USE_UNIT, USE, y))
    g.put("M_TANK", (g.TANK + 71, FUEL, y))
    g.put("M_TANK_BAR", (g.TANK_BAR, FUEL, 362))
    g.right("M_RANGE", g.WHITE44, 44, FUEL_END - 30, 352)
    g.put("M_BATTERY", (g.PERCENT + 101, BATTERY, y))
    g.put("M_VOLTS", (g.VOLTS + VOLTS_HIGH - VOLTS_LOW + 1, 912, y))
    g.put("M_DRIVE", (g.DRIVE, 270, 4))
    g.put("M_FLAP", (g.FLAP, 420, 4))
    g.put("M_MAPS", (g.MAPS, 608, 4))
    g.put("M_COOLING", (g.COOLING, 762, 4))
    g.put("M_WATER_TARGET", (g.WATER_TARGET + WATER_HIGH - WATER_LOW + 1, 356, 228))
    g.put("M_PEAK", (g.PEAK, 270, 56))


def place_split(g):
    g.split = True  # what iDrive's split screen leaves: 690 pixels
    g.put("M_SPLIT", (g.SPLIT, 0, 0))
    g.put("M_BOOST_BAR_SPLIT", (g.BOOST_BAR_SPLIT, 270, 56))
    g.put("M_BOOST_MARK_SPLIT", (g.BOOST_MARK_SPLIT, 268, 51))

    def shift(name, count, dx, dy=0):
        first = getattr(g, name)
        g.move(range(first, first + count), dx, dy)

    shift("M_BOOST", 2, 0)
    shift("M_BOOST_TARGET", 2, 672 - 1006)
    shift("M_RAIL", 3, 0)
    shift("M_RAIL_BAR", 2, 0)
    shift("M_RAIL_TARGET", 3, 0)
    for name, count in (("M_LAMBDA", 3), ("M_LAMBDA_BAR", 2), ("M_LAMBDA_TARGET", 1)):
        shift(name, count, 18 - 356, 52)
    shift("M_PRESSURE", 1, 356 - 694)
    shift("M_PRESSURE_BAR", 2, 356 - 694)
    for i, name in enumerate(("OIL", "COOLANT", "GEARBOX")):
        shift("M_" + name, 3, 226 * i - 338 * i - 104, 22)
    shift("M_CHARGE", 1, 0)
    shift("M_CABIN", 1, 0)
    shift("M_USE", 4, USE_SPLIT - USE)
    shift("M_RANGE", 3, 672 - FUEL_END)
    shift("M_DRIVE", 1, 0)
    shift("M_FLAP", 1, 0)
    # under the oil pressure, beside the mixture
    shift("M_MAPS", 1, 356 - 608, 188)
    shift("M_COOLING", 1, 516 - 762, 188)
    shift("M_TANK", 1, 0)


def build():
    g = Page()
    pack(g)
    pack_diesel(g)
    pack_imperial(g)
    g.next = 56900  # 56892 is iDrive's own flag
    g.pack("PRESSURE_TARGETS", pressure_targets())
    g.pack("PRESSURE_TARGETS_PSI", pressure_targets(True))
    place(g)
    place_split(g)
    place_imperial(g)
    g.names += [("CABIN_LOW", CABIN_LOW), ("CABIN_HIGH", CABIN_HIGH), ("VOLTS_LOW", VOLTS_LOW),
                ("VOLTS_HIGH", VOLTS_HIGH), ("WATER_LOW", WATER_LOW), ("WATER_HIGH", WATER_HIGH),
                ("PRESSURE_FULL", PRESSURE_FULL),
                ("LAST_MODEL", g.model - 1), ("LAST_IMAGE", g.next - 1)]
    return g


def ids(g):
    return ("// SPDX-License-Identifier: GPL-3.0-only\n// image and model ids, written by panel/layout.py\n"
            "#ifndef APPS_MY_DASH_PAGE_IMAGES_HPP\n#define APPS_MY_DASH_PAGE_IMAGES_HPP\n\nnamespace dash {\nenum {\n" +
            "".join(f"    {name} = {value},\n" for name, value in g.names)[:-2] + "\n};\n}\n#endif\n")


# what tools/build/language_packs.py draws again in another language
def Panel():
    g = build()
    g.generate = g.save
    return g


# writes the description and yields the installed images
def generate(xml):
    g = build()
    if IDS.read_text(encoding="utf-8") != ids(g):
        raise SystemExit("page/images.hpp is out of date: run panel/layout.py")
    return g.save(xml)


if __name__ == "__main__":
    IDS.write_text(ids(build()), encoding="utf-8", newline="\n")
