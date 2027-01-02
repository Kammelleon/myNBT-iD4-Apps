# SPDX-License-Identifier: GPL-3.0-only
# every image of the My BMW page, in the order of its ids
import math
import xml.etree.ElementTree as ET

from PIL import Image, ImageDraw

from art import COLD, WATER_HIGH, WATER_LOW, bars, markers, numerals, picture, pitch, segments, value_and_unit
from art import air_bar, leads, warmth, water_targets
from draw import GRAY, LIGHT, RED, WHITE, drawn_width, font, label
from icons import buttons, cooling_icons, drive_icons, flap_icons, map_icons
import wording

OIL_HOT, COOLANT_HOT, GEARBOX_HOT, AIR_HOT = 151, 118, 121, 65  # the Temperatures app's limits
# left edges in the bottom row; tank, consumption and range share one block over the fuel bar
CABIN, FUEL, FUEL_END, USE, USE_SPLIT, BATTERY = 134, 244, 790, 446, 366, 820
CABIN_LOW, CABIN_HIGH, VOLTS_LOW, VOLTS_HIGH = -30, 90, 90, 160  # volts in tenths


# three thin coloured lines, where a manual gearbox leaves charge air's old place empty
def lines():
    im = Image.new("RGBA", (130, 46))
    d = ImageDraw.Draw(im)
    for i, color in enumerate((LIGHT, "#16588e", RED)):
        x = i * 32
        d.polygon([(x + 3, 12), (x + 31, 12), (x + 28, 18), (x, 18)], fill=color)
    return im


# a caption that ends at `right`, in the language of the build
def ending(im, text, right, baseline, size):
    size = wording.fitted(text, size, drawn_width(text, size), right, "r", im)
    label(im, text, right - drawn_width(text, size), baseline, size)


# a manual gearbox reports no temperature: charge air takes its place
def words(split, manual=False, diesel=False):
    im = Image.new("RGBA", (690 if split else 1024, 374))
    d = ImageDraw.Draw(im)

    def text(x, y, s, size, color=GRAY, anchor="ls"):
        d.text((x, y), s, color, font=font(size), anchor=anchor)
    label(im, "BOOST", 18, 18, 20, 3)
    edge = 672 if split else 1006
    ending(im, "target", edge - 48, 32, 22)
    for name, x, y in (("LAMBDA", *((18, 196) if split else (356, 144))),):
        label(im, name, x, y, 17, 2)
        if not diesel:
            ending(im, "target", x + 200, y, 18)
    if not split:
        d.line([18, 186, 1006, 186], fill="#2a313b")
    y = 268 if split else 246
    for i, name in enumerate(("OIL", "COOLANT", "CHARGE AIR" if manual else "GEARBOX")):
        x = 18 + i * (226 if split else 338)
        label(im, name, x, y, 17, 2)
        if name == "COOLANT" and not split and not diesel:
            ending(im, "target", x + 154, y, 18)
    end = 672 if split else FUEL_END
    small = (("CABIN", CABIN),) if manual else (("CHARGE AIR", 18), ("CABIN", CABIN))
    for name, x in (*small, ("TANK", FUEL), ("RANGE", end - 54),
                    ("CONSUMPTION", USE_SPLIT if split else USE), ("BATTERY", BATTERY)):
        if x < im.width:
            label(im, name, x, 306, 17, 2)
    if not split:  # behind the widest voltage, once instead of in every image
        text(912 + math.ceil(font(44, "Bold").getlength("14.4")) + 6, 352, "V", 20)
    return im


def pack(g):
    p44, dot44 = pitch(44), 9
    g.pack("BACKDROP", [words(False)])
    g.pack("SPLIT", [words(True)])
    g.pack("WHITE70", numerals(70, WHITE))
    g.pack("LEAD70", leads(70, WHITE, 14))
    g.pack("GRAY22", numerals(22, GRAY))
    g.pack("LEAD22", leads(22, GRAY, 5))
    g.pack("WHITE32", numerals(32, WHITE))
    g.pack("WHITE32_DOT", numerals(32, WHITE, 7))
    g.pack("GRAY18", numerals(18, GRAY))
    g.pack("GRAY18_DOT", numerals(18, GRAY, 4))
    g.pack("WHITE44", numerals(44, WHITE))
    g.pack("BLUE44", numerals(44, COLD))
    g.pack("RED44", numerals(44, RED))
    g.pack("BOOST_BAR", bars(736, 20, 40, [LIGHT] * 40))
    g.pack("BOOST_MARK", markers(736, 20, 40, 30))
    g.pack("BOOST_BAR_SPLIT", bars(400, 20, 20, [LIGHT] * 20))
    g.pack("BOOST_MARK_SPLIT", markers(400, 20, 20, 30, 50))
    g.pack("SLIM_BAR", bars(312, 9, 24, [LIGHT] * 24))
    g.pack("SLIM_MARK", markers(312, 9, 24, 19, 50))
    # the lambda target as one image: 0.60 to 1.50, a dash, a blank
    targets = [f"{v / 100:.2f}" for v in range(60, 151)] + ["−", ""]
    g.pack("LAMBDA_TARGETS", [picture(48, 20, text, 48, 14, 18, GRAY, "rs") for text in targets])
    # the oil pressure as one image: 0.0 to 9.9 bar or a dash, then 0 to 99 (psi or grams of soot) or a dash
    for name, numbers in (("PRESSURE_TENTHS", [f"{v / 10:.1f}" for v in range(100)]),
                          ("PRESSURE_WHOLE", [str(v) for v in range(100)])):
        g.pack(name, [picture(64, 34, text, 64, 28, 32, WHITE, "rs") for text in numbers + ["−"]])
    # the rail's thousands and hundreds in one cell, blank below 100; 3999 is past any rail in bar or psi
    for name, size, color in (("LEAD32", 32, WHITE), ("LEAD18", 18, GRAY)):
        w = 2 * pitch(size)
        g.pack(name, [picture(w, size + 2, str(v) if v else "", w, size - 4, size, color, "rs") for v in range(40)])
    for name, hot in (("OIL", OIL_HOT), ("COOLANT", COOLANT_HOT), ("GEARBOX", GEARBOX_HOT)):
        g.pack(name + "_BAR", warmth(hot))
        g.names.append((name + "_HOT", hot))
    # a 60 litre tank with the reserve in red
    g.pack("TANK_BAR", bars(FUEL_END - FUEL, 8, 30, [RED] * 4 + [LIGHT] * 26))
    # 0-9 plain, 0-9 with the point, minus, blank, 0-9 as tens, all as wide as a digit with its point
    pt = p44 + dot44
    plain = [picture(pt, 46, c, p44 / 2, 40, 44, WHITE, "ms") for c in "0123456789"]
    dotted = [im.crop((0, 0, pt, 46)) for im in list(numerals(44, WHITE, dot44))[:10]]
    g.pack("TENTHS", plain + dotted + [picture(pt, 46, c, p44 / 2, 40, 44, WHITE, "ms") for c in "− "]
           # tens, right against the digit that follows
           + [picture(pt, 46, c, p44 / 2 + dot44, 40, 44, WHITE, "ms") for c in "0123456789"])
    g.pack("USE_UNIT", [picture(150, 46, t, x, 40, 20, GRAY, "ls", "Medium") for t in ("L/100", "L/h")
                        for x in (p44 + 6, 2 * pt - dot44 + 5, 3 * pt - dot44 + 5)])
    g.pack("TANK", [value_and_unit(str(v), "L") for v in range(71)] + [value_and_unit("−", "L")])
    g.pack("PERCENT", [value_and_unit(str(v), "%") for v in range(101)] + [value_and_unit("−", "%")])
    g.pack("CABINS", [value_and_unit(str(v).replace("-", "−"), "°C") for v in range(CABIN_LOW, CABIN_HIGH + 1)] +
           [value_and_unit("−", "°C")])
    g.pack("VOLTS", [value_and_unit("%.1f" % (v / 10), "", 100) for v in range(VOLTS_LOW, VOLTS_HIGH + 1)] +
           [value_and_unit("−", "", 100)])
    g.pack("DRIVE", drive_icons())
    g.pack("FLAP", flap_icons())
    g.pack("BUTTONS", buttons())
    for i, model in enumerate((28, 29, 27, 26)):
        ET.SubElement(g.tree.find(".//models"), "imageIdModel", id=str(model), imageId=str(g.BUTTONS + i))
    g.pack("MAPS", map_icons())
    g.pack("COOLING", cooling_icons())
    g.pack("PEAK", segments(736, 20, 40))
    g.pack("WATER_TARGET", water_targets())
    g.pack("BACKDROP_MANUAL", [words(False, True)])
    g.pack("SPLIT_MANUAL", [words(True, True)])
    g.pack("AIR_BAR", air_bar(AIR_HOT))
    g.names.append(("AIR_HOT", AIR_HOT))
    g.pack("LINES", [lines()])
