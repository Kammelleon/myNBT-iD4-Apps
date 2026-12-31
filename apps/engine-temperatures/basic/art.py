# SPDX-License-Identifier: GPL-3.0-only
# backdrops and labels for Temperatures
from PIL import Image, ImageDraw

from draw import frame, font, label, split_frame, spread, word, WHITE, LIGHT, RED

ROWS = (("COOLANT", 118), ("OIL", 151), ("GEARBOX", 121))
LOWER, HIGHER = 53, 33  # how far the warm-up time and the engine move together in a manual car
STATES = (("", WHITE), ("WARMING", WHITE), ("READY", LIGHT), ("TOO HOT", RED))
# axis labels of the temperature bars and the charge air bar
SCALES = {"°C": (["40", "70", "100", "130", "160"], ["0", "30", "60", "90"]),
          "°F": (["104", "158", "212", "266", "320"], ["32", "86", "140", "194"])}


def names(manual):
    return [name for name, _ in ROWS[:2]] + ["CHARGE AIR" if manual else ROWS[2][0]]


# a manual car has charge air in the third row, and the warm-up time and the engine share the space on the right
def backdrop(unit="°C", manual=False):
    bars, air = SCALES[unit]
    image = frame()
    label(image, "TEMPERATURES" if manual else "ENGINE AND GEARBOX", 142, 17, 20, 3)
    for i, name in enumerate(names(manual)):
        y = 66 + 111*i
        label(image, name, 18, y, 20, 3)
        label(image, unit, 674, y, 20)
        spread(image, air if manual and i == 2 else bars, 18, 694, y+52, 15, 1)
    warm, engine = (73+LOWER, 283-HIGHER) if manual else (73, 283)
    label(image, "WARM AFTER", 763, warm, 18, 3)
    label(image, "MIN", 989, warm, 20)
    if not manual:
        label(image, "CHARGE AIR", 763, 189, 18, 3)
        label(image, unit, 1003, 189, 20)
        spread(image, air, 763, 1020, 237, 15, 1)
    label(image, "ENGINE", 763, engine, 18, 3)
    return image


def split_backdrop(unit="°C", manual=False):
    image = split_frame()
    bars, air = SCALES[unit]
    label(image, "TEMPERATURES" if manual else "ENGINE AND GEARBOX", 142, 17, 20, 3)
    for i, name in enumerate(names(manual)):
        label(image, name, 18, 74+90*i, 20, 3)
        label(image, unit, 640, 74+90*i, 20)
    # the three bars share one scale, unless charge air is among them
    if manual:
        spread(image, bars, 18, 662, 218, 15, 1)
    spread(image, air if manual else bars, 18, 662, 308, 15, 1)
    label(image, "WARM AFTER" if manual else "CHARGE AIR", 18, 360, 18, 3)
    label(image, "MIN" if manual else unit, 256, 360, 20)
    label(image, "ENGINE", 340, 360, 18, 3)
    return image


def caption(text, color, large=False):
    image = Image.new("RGBA", (256, 50) if large else (110, 24))
    if large:
        word(image, text or "−", 0, 44, 44, color)
    else:
        label(image, text, 0, 20, 17, 2, color)
    return image


def fan_label():
    image = Image.new("RGBA", (257, 24))
    label(image, "FAN", 0, 20, 18, 3)
    label(image, "%", 226, 20, 20)
    return image


def symbols(chars, width, size, color=WHITE):
    for char in chars:
        image = Image.new("RGBA", (width, size))
        ImageDraw.Draw(image).text((width//2, size-4), char, color, font=font(size, "Bold"), anchor="ms")
        yield image
