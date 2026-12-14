# SPDX-License-Identifier: GPL-3.0-only
# Trip and Fuel image database and Classic component positions
from pathlib import Path

from PIL import Image, ImageDraw

from draw import frame, font, glyphs, label, spread, track, WHITE, GRAY, SCALE, LIGHT, RED
from sport_panel import Panel as SportPanel


def backdrop():
    image = frame()
    label(image, "FUEL AND TRIP", 146, 16, 20, 3)
    label(image, "CONSUMPTION NOW", 18, 78, 20, 3)
    label(image, "RANGE", 18, 187, 20, 3)
    label(image, "KM", 676, 187, 20)
    spread(image, ["0", "5", "10", "15", "20+"], 18, 701, 133, 15, 1, False)
    spread(image, ["0", "20", "40", "60", "80 L"], 18, 701, 242, 15, 1, False)
    for x, name, unit, offset in [(18, "AVERAGE", "L/100 KM", 87), (264, "AVERAGE SPEED", "KM/H", 76),
                                  (508, "ODOMETER", "KM", 151)]:
        label(image, name, x, 280, 18, 3)
        label(image, unit, x+offset, 332, 20)
        label(image, "TOTAL" if name == "ODOMETER" else "SINCE RESET", x, 359, 15, 2, SCALE)
    for y, name, unit in [(78, "OUTSIDE", "\u00b0C"), (194, "BATTERY", "%"), (310, "CABIN", "\u00b0C")]:
        label(image, name, 763, y, 18, 3)
        label(image, unit, 1003, y, 20)
    return image


def digits(width, size, color):
    for image in glyphs(width, size):
        tint = Image.new("RGBA", image.size, color)
        tint.putalpha(image.getchannel("A"))
        yield tint
    for char in "0123456789 ":
        image = Image.new("RGBA", (width+size//4, size))
        if char != " ":
            ImageDraw.Draw(image).text((0, size-4), "."+char, color, font=font(size, "Bold"), anchor="ls")
        yield image


def captions(width, items, size=17, spacing=2):
    for text, color in items:
        image = Image.new("RGBA", (width, 25))
        label(image, text, 0, 21, size, spacing, color)
        yield image


def prefix(image, source, count):
    if not count:
        return image
    mask = Image.new("1", image.size)
    x = 17*count - 2
    ImageDraw.Draw(mask).polygon([(0, 0), (x+5, 0), (x, 19), (0, 19)], 1)
    return Image.composite(source, image, mask)


def tank():
    dark = list(track(["#3a1216"]*5 + [WHITE]*35, 682, 20, 5, 3))[5]
    for level, image in enumerate(track([RED]*5 + [WHITE]*35, 682, 20, 5, 3)):
        yield prefix(dark, image, level) if level < 5 else image


def consumption():
    blue = list(track([LIGHT]*40, 682, 20, 5, 3))[-1]
    for lit, image in enumerate(track([WHITE]*40, 682, 20, 5, 3)):
        yield image
        for count in range(1, lit+1):
            yield prefix(image, blue, count)


class Panel(SportPanel):
    def __init__(self):
        super().__init__(Path(__file__).resolve().parents[1] / "page/template.xml")

    def cells(self, model, base, count, right, baseline, fraction=False, group=False):
        width, size = self.images[base].size
        y = baseline-size+4
        if fraction:
            right -= self.images[base+22].width
            self.place(model+count, base+22, right, y)
        for i in range(count):
            right -= width + (7 if group and i == 3 else 0)
            self.place(model+i, base+(11 if i else 10), right, y)

    def generate(self, target):
        self.add(55000, [backdrop()])
        self.place(31, 55000, 0, 0)
        self.add(55001, digits(30, 64, WHITE))
        self.add(55024, digits(23, 48, WHITE))
        self.add(55047, digits(27, 56, WHITE))
        self.add(55070, digits(27, 56, LIGHT))
        self.add(55093, glyphs(10, 17))
        self.add(55105, captions(174, [("", WHITE), ("BELOW AVERAGE", LIGHT), ("ABOVE AVERAGE", WHITE)]))
        self.add(55108, captions(82, [("L/100 KM", GRAY), ("L/H", GRAY)], 20, 0))
        self.add(55110, captions(118, [("", WHITE), ("L IN TANK", WHITE), ("RESERVE", RED)]))
        self.add(55113, tank())
        self.add(55154, consumption())
        self.cells(32, 55001, 3, 621, 78, True)
        self.place(36, 55109, 627, 57)
        self.place(37, 55105, 247, 57)
        self.place(38, 55154, 18, 93)
        self.cells(39, 55001, 4, 670, 187)
        self.cells(43, 55093, 3, 137, 187)
        self.place(46, 55111, 142, 166)
        self.place(47, 55113, 18, 202)
        self.cells(48, 55024, 2, 99, 332, True)
        self.cells(51, 55024, 3, 334, 332)
        self.cells(54, 55024, 6, 653, 332, group=True)
        self.cells(60, 55047, 3, 997, 78, True)
        self.cells(64, 55047, 3, 997, 194)
        self.cells(67, 55047, 3, 997, 310, True)
        return self.save(target)
