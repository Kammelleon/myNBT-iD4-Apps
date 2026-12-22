# SPDX-License-Identifier: GPL-3.0-only
# interval labels, speed scales and fractional seconds for the Acceleration bar
from PIL import Image

from band import Band
from draw import WHITE
from slanted import MARGIN, caption, cell, flat, hairline, stripes, text_width, write
from split_screen import WIDTH

FULL, SPLIT = Band(1010, 34), Band(676, 34)
ELAPSED, SPEED, RESULT = 200, 84, 44
INTERVALS = ((0, 100), (100, 200), (80, 120), (0, 60), (60, 130), (0, 160))
ROWS = (82, 142, 202)


def interval(index):
    lower, upper = INTERVALS[index]
    return "¼ MILE" if index == 5 else f"{lower} – {upper}"


def backdrop(split, imperial):
    image = Image.new("RGBA", (WIDTH if split else 1024, 374))
    stripes(image, 8, 10)
    caption(image, "MPH" if imperial else "KM/H", 600 if split else 550, 206, 22)
    image.alpha_composite((SPLIT if split else FULL).track(), (4, 252))
    if not split:
        hairline(image, 664, 14, 636, 212, 90)
        caption(image, "LAST", 884, 26, 18, "r")
        caption(image, "BEST", 994, 26, 18, "r")
        for i, baseline in enumerate(ROWS):
            caption(image, interval(i + 3*imperial), 680, baseline, 20)
    return flat(image, 128)


def titles():
    for index in range(len(INTERVALS)):
        image = Image.new("RGBA", (240, 26))
        suffix = " KM/H" if index < 3 else " MPH" if index < 5 else ""
        caption(image, interval(index) + suffix, 2, 18, 22)
        yield flat(image, 32)


def scales(band):
    for lower, upper in INTERVALS:
        yield band.numbers([(f"{lower + (upper-lower)*i/4:g}", i/4) for i in range(5)], 20)


def part_width(size):
    return round(text_width(".", size, "Bold")) + cell(size)


def fractions(size, color=WHITE):
    large = size == ELAPSED
    width = part_width(size) + 2*MARGIN + (40 if large else 0)
    for digit in range(11):
        image = Image.new("RGBA", (width, round(size*.82)))
        baseline = image.height-4
        if digit < 10:
            write(image, f".{digit}", MARGIN-size*.055, baseline, size, color, "Bold")
            if large:
                caption(image, "S", MARGIN+part_width(size)+14, baseline, 34)
        elif not large:
            write(image, "−", width/2, baseline, size, color, "Bold", anchor="m")
        yield flat(image, 32)
