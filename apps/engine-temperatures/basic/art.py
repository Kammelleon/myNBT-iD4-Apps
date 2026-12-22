# SPDX-License-Identifier: GPL-3.0-only
# backdrops and labels for Temperatures
from PIL import Image, ImageDraw

from draw import frame, font, label, split_frame, spread, WHITE, LIGHT, RED

ROWS = (("COOLANT", 118), ("OIL", 151), ("GEARBOX", 121))
STATES = (("", WHITE), ("WARMING", WHITE), ("READY", LIGHT), ("TOO HOT", RED))
# axis labels of the temperature bars and the charge air bar
SCALES = {"°C": (["40", "70", "100", "130", "160"], ["0", "30", "60", "90"]),
          "°F": (["104", "158", "212", "266", "320"], ["32", "86", "140", "194"])}


def backdrop(unit="°C"):
    bars, air = SCALES[unit]
    image = frame()
    label(image, "ENGINE AND GEARBOX", 142, 17, 20, 3)
    for i, (name, _) in enumerate(ROWS):
        y = 66 + 111*i
        label(image, name, 18, y, 20, 3)
        label(image, unit, 674, y, 20)
        spread(image, bars, 18, 694, y+52, 15, 1)
    label(image, "WARM AFTER", 763, 73, 18, 3)
    label(image, "MIN", 989, 73, 20)
    label(image, "CHARGE AIR", 763, 189, 18, 3)
    label(image, unit, 1003, 189, 20)
    spread(image, air, 763, 1020, 237, 15, 1)
    label(image, "ENGINE", 763, 283, 18, 3)
    return image


def split_backdrop(unit="°C"):
    image = split_frame()
    label(image, "ENGINE AND GEARBOX", 142, 17, 20, 3)
    for i, (name, _) in enumerate(ROWS):
        label(image, name, 18, 74+90*i, 20, 3)
        label(image, unit, 640, 74+90*i, 20)
    spread(image, SCALES[unit][0], 18, 662, 308, 15, 1)
    label(image, "CHARGE AIR", 18, 360, 18, 3)
    label(image, unit, 256, 360, 20)
    label(image, "ENGINE", 340, 360, 18, 3)
    return image


def caption(text, color, large=False):
    image = Image.new("RGBA", (256, 50) if large else (110, 24))
    if large:
        ImageDraw.Draw(image).text((0, 44), text or "−", color, font=font(44, "Bold"), anchor="ls")
    else:
        label(image, text, 0, 20, 17, 2, color)
    return image


def symbols(chars, width, size, color=WHITE):
    for char in chars:
        image = Image.new("RGBA", (width, size))
        ImageDraw.Draw(image).text((width//2, size-4), char, color, font=font(size, "Bold"), anchor="ms")
        yield image
