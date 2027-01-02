# SPDX-License-Identifier: GPL-3.0-only
# the dial of the pressure and the captions beside it
from PIL import Image, ImageDraw

from dial import Dial
from drawn_panel import UNITS
from slanted import RED, caption, cool, flat, hairline, stripes, write

CENTER = 172, 194
DIAL = Dial(340, color=cool)
TOP = CENTER[0] - DIAL.size // 2, CENTER[1] - DIAL.size // 2
RIGHT = 616  # of the lowest and the highest value
ROWS = 178, 318


def backdrop(unit, marks):
    image = Image.new("RGBA", (690, 374))
    image.alpha_composite(DIAL.ring(), TOP)
    image.alpha_composite(DIAL.numbers([(str(mark), i / 4) for i, mark in enumerate(marks)]), TOP)
    caption(image, "PRESSURE", CENTER[0], 268, 19, "m")
    write(image, unit, CENTER[0] - 6, 302, 24, anchor="m")
    caption(image, "TARGET", CENTER[0] - 95, 353, 20, color=RED)
    stripes(image, 402, 10)
    for name, baseline in zip(("LOWEST", "HIGHEST"), ROWS):
        caption(image, name, 390, baseline - 76, 20)
        write(image, unit, RIGHT + 8, baseline, 28)
    hairline(image, 378, ROWS[0] + 28, 686, ROWS[0] + 28, 60)
    return flat(image, 72)


def tile(i):
    image = DIAL.large()
    ImageDraw.Draw(image).polygon(DIAL.blade(i), RED)
    return DIAL.reduced(image)


def backdrops():
    return (backdrop(*unit) for unit in UNITS)
