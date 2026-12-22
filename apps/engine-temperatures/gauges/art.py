# SPDX-License-Identifier: GPL-3.0-only
# the temperature dials, charge air band and engine state
from PIL import Image

from band import Band
from dial import BLADES, Dial
from draw import WHITE
from slanted import caption, flat, hairline, stripes, write

DIALS = (("COOLANT", 118), ("OIL", 151), ("GEARBOX", 121))
RING = Dial(230, sectors=6)
AIR = Band(250, 13, red=17, sectors=4)
STATES = BLADES + 2


def backdrop(width, pitch, unit):
    image = Image.new("RGBA", (width, 374))
    stripes(image, 8, 10)
    labels = (40, 80, 120, 160) if unit == "°C" else (104, 176, 248, 320)
    for i, (name, red) in enumerate(DIALS):
        dial = Dial(230, red=round((red - 40) * RING.count / 120), sectors=6)
        left = i * pitch
        image.alpha_composite(dial.ring(), (left, 64))
        image.alpha_composite(dial.numbers([(str(n), k/3) for k, n in enumerate(labels)], 16), (left, 64))
        caption(image, unit, left+115, 224, 18, "m")
        caption(image, name, left+115, 302, 22, "m")
    if width == 690:
        caption(image, "CHARGE AIR", 16, 354, 20)
        write(image, unit, 219, 354, 22)
        caption(image, "ENGINE", 348, 354, 20)
    else:
        hairline(image, 742, 20, 720, 350, 90)
        caption(image, "CHARGE AIR", 764, 74, 22)
        write(image, unit, 940, 140, 24)
        image.alpha_composite(AIR.track(), (756, 162))
        air = (0, 30, 60, 90) if unit == "°C" else (32, 86, 140, 194)
        image.alpha_composite(AIR.numbers([(str(n), i/3) for i, n in enumerate(air)], 16), (756, 179))
        caption(image, "ENGINE", 764, 262, 22)
    return flat(image, 128)


def symbol(text, width, size, color=WHITE):
    image = Image.new("RGBA", (width, size))
    write(image, text, 2, size-4, size, color, "Bold")
    return flat(image)
