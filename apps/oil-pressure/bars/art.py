# SPDX-License-Identifier: GPL-3.0-only
# one long bar of the pressure and the captions around it
from PIL import Image

from band import Band
from drawn_panel import UNITS
from slanted import RED, caption, cool, flat, hairline, stripes, write

BAND = Band(676, 40, color=cool)
SPOT = 6, 136
NOW = 598, 114  # where the pressure ends and its baseline
EXTREMES = (262, 344), (606, 344)


def backdrop(unit, marks):
    image = Image.new("RGBA", (690, 374))
    stripes(image, 8, 10)
    caption(image, "PRESSURE", 10, 112, 26)
    caption(image, "TARGET", 150, 109, 20, color=RED)
    write(image, unit, NOW[0] + 10, NOW[1], 32)
    image.alpha_composite(BAND.track(), SPOT)
    image.alpha_composite(BAND.numbers([(str(mark), i / 4) for i, mark in enumerate(marks)], 18), (SPOT[0], SPOT[1] + 46))
    hairline(image, 10, 226, 680, 226, 60)
    hairline(image, 356, 244, 340, 358, 60)
    for name, left, (right, baseline) in zip(("LOWEST", "HIGHEST"), (10, 372), EXTREMES):
        caption(image, name, left, baseline - 72, 20)
        write(image, unit, right + 8, baseline, 26)
    return flat(image, 72)


def tile(i):
    return BAND.drawn([(i, RED)])


def backdrops():
    return (backdrop(*unit) for unit in UNITS)
