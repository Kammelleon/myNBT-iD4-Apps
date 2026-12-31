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


# a manual car has charge air on the third dial and the engine alone in the space beside or below it
def backdrop(width, pitch, unit, manual=False):
    image = Image.new("RGBA", (width, 374))
    stripes(image, 8, 10)
    oil = (40, 80, 120, 160) if unit == "°C" else (104, 176, 248, 320)
    air = (0, 30, 60, 90) if unit == "°C" else (32, 86, 140, 194)
    for i, (name, red) in enumerate(DIALS):
        first, labels = round((red - 40) * RING.count / 120), oil
        if manual and i == 2:
            name, first, labels = "CHARGE AIR", 26, air
        dial = Dial(230, red=first, sectors=6)
        left = i * pitch
        image.alpha_composite(dial.ring(), (left, 64))
        image.alpha_composite(dial.numbers([(str(n), k/3) for k, n in enumerate(labels)], 16), (left, 64))
        caption(image, unit, left+115, 224, 18, "m")
        caption(image, name, left+115, 302, 22, "m")
    if manual:
        if width != 690:
            hairline(image, 742, 20, 720, 350, 90)
        caption(image, "ENGINE", *((222, 354, 20) if width == 690 else (764, 164, 22)))
    elif width == 690:
        caption(image, "CHARGE AIR", 16, 354, 20)
        write(image, unit, 219, 354, 22)
        caption(image, "ENGINE", 348, 354, 20)
    else:
        hairline(image, 742, 20, 720, 350, 90)
        caption(image, "CHARGE AIR", 764, 74, 22)
        write(image, unit, 940, 140, 24)
        image.alpha_composite(AIR.track(), (756, 162))
        image.alpha_composite(AIR.numbers([(str(n), i/3) for i, n in enumerate(air)], 16), (756, 179))
        caption(image, "ENGINE", 764, 262, 22)
    return flat(image, 128)


def symbol(text, width, size, color=WHITE):
    image = Image.new("RGBA", (width, size))
    write(image, text, 2, size-4, size, color, "Bold")
    return flat(image)


def fan_label():
    image = Image.new("RGBA", (252, 30))
    caption(image, "FAN", 8, 22, 22)
    write(image, "%", 227, 22, 24)
    return flat(image)
