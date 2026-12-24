# SPDX-License-Identifier: GPL-3.0-only
# backdrops and labels for Health
from pathlib import Path
import re

from PIL import Image, ImageDraw
from draw import LIGHT, RED, WHITE, font, frame, label, split_frame, spread

ROWS = (("BOOST", ("0.00", "1.00", "2.00")), ("RAIL PRESSURE", ("0", "100", "200")),
        ("LAMBDA", ("0.60", "1.00", "1.40")))
SCALES = Path(__file__).resolve().parents[1] / "scales.inc"
TEMPS = re.findall(r'SCALE\(\w+, "([^"]+)", (\d+), (\d+), (\d+)\)', SCALES.read_text())
assert len(TEMPS) == 3
MODELS, CELLS = (32, 46, 58), (4, 3, 3)
PSI = ("0", "14.5", "29")
DIESEL = (("BOOST", ("0.00", "1.50", "3.00")), ("RAIL PRESSURE", ("0", "1250", "2500")),
          ("LAMBDA", ("1.00", "2.50", "4.00")))
DIESEL_PSI = ("0", "21.8", "43.5")


def fahrenheit(text):
    return str(round(int(text) * 1.8 + 32))


# psi and Fahrenheit relabel the boost and temperature scales; the bars keep their metric ranges
def rows(psi, diesel):
    """name, scale and whether there is a target to compare with"""
    for i, (name, scale) in enumerate(DIESEL if diesel else ROWS):
        yield name, (DIESEL_PSI if diesel else PSI) if psi and i == 0 else scale, i < 2 or not diesel


def backdrop(psi=False, hot=False, diesel=False):
    image = frame()
    label(image, "ACTUAL AGAINST TARGET", 146, 16, 20, 3)
    for i, (name, scale, target) in enumerate(rows(psi, diesel)):
        y = 44 + 112*i
        label(image, name, 18, y, 18, 3)
        if i != 2:
            label(image, "PSI" if psi and i == 0 else "BAR", 177, y+62, 22, 2)
        if target:
            label(image, "TARGET", 275, y+6, 18, 2)
            label(image, "DIFF", 578, y+6, 18, 2)
        spread(image, scale, 275, 696, y+68, 15, 1, False)
    for i, (name, *scale) in enumerate(TEMPS):
        y = 72 + 116*i
        label(image, name, 763, y, 18, 3)
        label(image, "\u00b0F" if hot else "\u00b0C", 1005, y, 20)
        spread(image, [fahrenheit(t) for t in scale] if hot else scale, 763, 1020, y+46, 14, 0)
    return image


def split_backdrop(psi=False, diesel=False):
    image = split_frame()
    label(image, "ACTUAL AGAINST TARGET", 146, 16, 20, 3)
    for i, (name, scale, target) in enumerate(rows(psi, diesel)):
        y = 90 + 114*i
        label(image, name, 18, y-2, 20, 3)
        if i != 2:
            label(image, "PSI" if psi and i == 0 else "BAR", 438, y, 20, 2)
        if target:
            label(image, "TARGET", 514, y-2, 18, 2)
        spread(image, scale, 18, 662, y+48, 15, 1, False)
    return image


def glyphs(pitch, size, color):
    face = font(size, "Bold")
    for char in "0123456789\u2212 +n/a" + "0123456789":
        image = Image.new("RGBA", (pitch+pitch//2, size+4))
        draw = ImageDraw.Draw(image)
        draw.text((pitch//2, size-4), char, color, font=face, anchor="ms")
        yield image


def numerals(pitch, size, color):
    for i, image in enumerate(glyphs(pitch, size, color)):
        if i >= 16:
            ImageDraw.Draw(image).text((pitch+pitch//6, size-4), ".", color, font=font(size, "Bold"), anchor="ms")
        yield image


# the hundreds of a rail pressure as one image, then a blank and the first letter of n/a
def hundreds(pitch, size, color):
    face = font(size, "Bold")
    for text in [*map(str, range(31)), "", "n"]:
        image = Image.new("RGBA", (2*pitch + pitch//2, size+4))
        for i, char in enumerate(reversed(text)):
            ImageDraw.Draw(image).text((pitch + pitch//2 - i*pitch, size-4), char, color, font=face, anchor="ms")
        yield image


def markers(span):
    for k in range(-1, 101):
        image = Image.new("RGBA", (span+13, 34))
        if k >= 0:
            x = 6 + round(span*k/100)
            ImageDraw.Draw(image).polygon([(x+3, 0), (x+5, 0), (x-3, 33), (x-5, 33)], WHITE)
        yield image


def messages():
    for text, color in (("", WHITE), ("ON TARGET", LIGHT), ("OUT OF TOLERANCE", RED)):
        image = Image.new("RGBA", (250, 26))
        label(image, text, 250-font(20).getlength(text)-3*len(text), 20, 20, 3, color)
        yield image
    for text in ("", "max"):
        image = Image.new("RGBA", (45, 24))
        label(image, text, 0, 20, 18, 1, LIGHT)
        yield image
