# SPDX-License-Identifier: GPL-3.0-only
# temperature scales, fixed captions and the engine state
from PIL import Image

from band import Band
from draw import WHITE
from slanted import LIGHT, RED, caption, cell, flat, hairline, stripes, write

ROWS = ("COOLANT", "OIL", "GEARBOX")
BARS = [Band(496, 28, red=round((hot-40)*36/120), sectors=6) for hot in (118, 151, 121)]
AIR = Band(250, 18, red=22, sectors=5)


def scale(image, bar, x, y, marks, fahrenheit):
    image.alpha_composite(bar.track(), (x, y))
    labels = [(str(round(c*1.8+32) if fahrenheit else c), i/3) for i, c in enumerate(marks)]
    image.alpha_composite(bar.numbers(labels, 16), (x, y + bar.height + 5))


def backdrop(width, fahrenheit):
    image = Image.new("RGBA", (width, 374))
    for i, name in enumerate(ROWS):
        y = 32 + 122*i
        caption(image, name, 8, y, 23)
        scale(image, BARS[i], 188, y+10, (40, 80, 120, 160), fahrenheit)
        if i < 2:
            hairline(image, 10, y+85, 680, y+85, 60)
    if width == 1024:
        hairline(image, 742, 14, 712, 356, 90)
        caption(image, "CHARGE AIR", 764, 32, 23)
        write(image, "°F" if fahrenheit else "°C", 940, 104, 28)
        scale(image, AIR, 752, 126, (0, 30, 60, 90), fahrenheit)
        stripes(image, 764, 220)
        caption(image, "ENGINE", 764, 268, 23)
    return flat(image, 128)


def label(text, width, size, offset=0, color=WHITE):
    image = Image.new("RGBA", (width, size))
    write(image, text, offset, size-4, size, color, "Bold")
    return flat(image)


def states():
    for text, color in (("−", WHITE), ("WARMING", LIGHT), ("READY", WHITE), ("HOT", RED)):
        yield label(text, 252, 60 if text == "WARMING" else 64, 0, color).crop((0, 0, 252, 64))


def units():
    for unit in ("°C", "°F"):
        for i in range(3):
            image = Image.new("RGBA", (120, 30))
            write(image, unit, 10+i*cell(66), 24, 26)
            yield flat(image)
