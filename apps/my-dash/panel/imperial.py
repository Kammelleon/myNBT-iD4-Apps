# SPDX-License-Identifier: GPL-3.0-only
# the captions that change with the units, and the images only imperial units need
from PIL import Image, ImageDraw

from art import WATER_HIGH, WATER_LOW, picture, pitch, value_and_unit, water_targets
from images import ending
from draw import GRAY, SCALE, WHITE, font, label

# the Fahrenheit of -30 to 90 degrees Celsius, the cabin's range
F_LOW, F_HIGH, GALLONS = -22, 194, 19


# every caption the units name, in one image per layout: iDrive draws only 60 images of a page
def captions(split, diesel, psi, fahrenheit, miles):
    im = Image.new("RGBA", (690 if split else 1024, 374))
    d = ImageDraw.Draw(im)

    def text(x, y, s, size, color=GRAY, anchor="ls"):
        d.text((x, y), s, color, font=font(size), anchor=anchor)
    text(142, 84, "psi" if psi else "bar", 22)
    w, full = 400 if split else 736, 2.5 if diesel else 1
    for v in (0, .2, .4, .6, .8, 1) if diesel else (0, .25, .5, .75, 1):
        number = "%d" % round(v * full * 14.5038) if psi else "%g" % round(v * full, 2)
        text(270 + v * (w - 4), 100, number, 18, SCALE, "ms")
    label(im, "RAIL " + (("kpsi" if diesel else "psi") if psi else "bar"), 18, 144, 17, 2)
    # a diesel's rail and a rail in psi have four digits
    ending(im, "target", 18 + (188 if diesel or psi else 200), 144, 18)
    oil = "SOOT g" if diesel else "OIL PRESSURE " + ("psi" if psi else "bar")
    label(im, oil, 356 if split else 694, 144, 17, 2)
    if not diesel:
        ending(im, "target", (356 if split else 694) + 205, 144, 18)
    y = 268 if split else 246
    for i in range(3):
        text(18 + i * (226 if split else 338) + (206 if split else 310), y, "°F" if fahrenheit else "°C", 20,
             anchor="rs")
    text(672 if split else 790, 352, "mi" if miles else "km", 20, anchor="rs")
    return im


# digits with the point squeezed into the same cell, then minus and blank
def pointed(size):
    p = pitch(size)
    for c in "0123456789− ":
        im = picture(p, size + 2, c, p / 2 - 2, size - 4, size, WHITE if size > 20 else GRAY, "ms")
        if c.isdigit():
            ImageDraw.Draw(im).text((p - 2, size - 4), ".", WHITE if size > 20 else GRAY, font=font(size, "Bold"),
                                    anchor="ms")
        yield im


def pack_imperial(g):
    # in the order of the page's index: 8 for psi, 4 for Fahrenheit, 2 for miles, 1 for a diesel
    for name, split in (("UNITS", False), ("UNITS_SPLIT", True)):
        g.pack(name, [captions(split, i & 1, i & 8, i & 4, i & 2) for i in range(16)])
    g.pack("WHITE32_POINT", pointed(32))
    g.pack("GRAY18_POINT", pointed(18))
    g.pack("CABINS_F", [value_and_unit(str(v).replace("-", "−"), "°F") for v in range(F_LOW, F_HIGH + 1)] +
           [value_and_unit("−", "°F")])
    g.pack("WATER_TARGET_F", water_targets(True))
    # mpg and km/l while moving, then gallons an hour, each after one, two and three digits
    p44, pt = pitch(44), pitch(44) + 9
    g.pack("USE_IMPERIAL", [picture(150, 46, t, x, 40, 20, GRAY, "ls", "Medium") for t in ("mpg", "km/l", "gal/h")
                            for x in (p44 + 6, 2 * pt - 4, 3 * pt - 4)])
    g.pack("TANK_GAL", [value_and_unit(str(v), "gal") for v in range(GALLONS)] + [value_and_unit("−", "gal")])
    g.names += [("F_LOW", F_LOW), ("F_HIGH", F_HIGH), ("GALLONS", GALLONS)]


# after the other places, so the model ids before these stay
def place_imperial(g):
    g.split = False
    g.put("M_UNITS", (g.UNITS, 0, 0))
    g.split = True
    g.put("M_UNITS_SPLIT", (g.UNITS_SPLIT, 0, 0))
