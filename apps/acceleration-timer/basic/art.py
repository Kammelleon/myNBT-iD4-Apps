# SPDX-License-Identifier: GPL-3.0-only
# backdrops, interval captions and speed trace images

from PIL import Image, ImageDraw
from draw import frame, font, label, split_frame, spread, OFF, WHITE, GRAY, SCALE, LIGHT, RED

INTERVALS = ("0–100", "100–200", "80–120")
# imperial: the same three result slots, the last one the quarter mile
IMPERIAL = ("0–60", "60–130", "¼ MILE")
AXES = {"KM/H": ((0, 25), (100, 25), (80, 10)), "MPH": ((0, 15), (60, 17.5), (0, 40))}
STATUS = (("WAITING", GRAY), ("READY", GRAY), ("RUNNING", LIGHT),
          ("DONE", WHITE), ("DONE · NEW BEST", WHITE), ("ABORTED", RED))


def backdrop(unit="KM/H"):
    image = frame()
    label(image, unit, 646, 117, 20, 2)
    label(image, "SPEED TRACE", 18, 228, 15, 3)
    for text, x in (("LAST", 878), ("BEST", 971)):
        label(image, text, x, 38, 16, 3)
    label(image, unit + " · SECONDS", 763, 362, 14, 2, SCALE)
    for line in [(18, 334, 693, 334)] + [(763, y, 1020, y) for y in range(52, 341, 96)]:
        ImageDraw.Draw(image).line(line, (255, 255, 255, 36))
    return image


def split_backdrop(unit="KM/H"):
    image = split_frame()
    first = "0–60" if unit == "MPH" else "0–100"
    label(image, f"{first} {unit}", 142, 21, 20, 3)
    label(image, unit, 620, 114, 20, 2)
    spread(image, speeds(AXES[unit][0], unit), 18, 662, 172, 15, 1, False)
    for text, right in (("LAST", 480), ("BEST", 662)):
        label(image, text, right - font(16).getlength(text) - 9, 214, 16, 3)
    label(image, first, 18, 266, 26, 3, WHITE)
    return image


# five evenly spaced speeds from start in steps, the last with its unit
def speeds(scale, unit):
    start, step = scale
    return [f"{start+i*step:g}" for i in range(4)] + [f"{start+4*step:g} {unit}"]


def caption(text, color, width, spacing=3, right=False):
    image = Image.new("RGBA", (width, 26))
    x = width - font(20).getlength(text) - spacing*len(text) if right else 0
    label(image, text, x, 21, 20, spacing, color)
    return image


def fractions():
    for digit in "0123456789 ":
        image = Image.new("RGBA", (115, 118))
        if digit != " ":
            ImageDraw.Draw(image).text((0, 114), "."+digit, WHITE, font=font(118, "Bold"), anchor="ls")
            label(image, "S", 91, 114, 22, 2)
        yield image


def axis(texts):
    image = Image.new("RGBA", (676, 22))
    spread(image, texts, 0, 676, 16, 15, 1, False)
    return image


def columns():
    for color in (OFF, "#2f8ae0", LIGHT):
        for height in ([3] if color == OFF else range(6, 97, 6)):
            image = Image.new("RGBA", (24, 96))
            ImageDraw.Draw(image).rectangle((0, 96-height, 23, 95), color)
            yield image


def seconds(color):
    face = font(46, "Bold")
    for value in range(122):
        image = Image.new("RGBA", (66, 46))
        if value < 121:
            ImageDraw.Draw(image).text((65, 42), str(value), color, font=face, anchor="rs")
        yield image.resize((55, 46))
    for value in range(11):
        image = Image.new("RGBA", (36, 46))
        x, text, anchor = (0, f".{value}", "ls") if value < 10 else (35, "\u2212", "rs")
        ImageDraw.Draw(image).text((x, 42), text, color, font=face, anchor=anchor)
        yield image.resize((30, 46))
