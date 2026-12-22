# SPDX-License-Identifier: GPL-3.0-only
# the parts of the design with two bars that do not move: tracks, captions, units and scale numbers
from PIL import Image

from band import Band
from slanted import caption, cell, flat, hairline, stripes, text_width, write

LB_FT = 0.737562
RPM_LIMITS = (6000, 7000, 8000, 9000)
NM_STEPS = {500: 100, 600: 100, 640: 80, 700: 100, 750: 150, 800: 100, 900: 100, 1000: 200}

LEFT, WIDTH, HEIGHT = 4, 676, 30
# the engine speed turns red over its last eighth, on the scale to 8000 from 7000 on
RPM_BAR, NM_BAR = Band(WIDTH, HEIGHT, red=42), Band(WIDTH, HEIGHT)
# baselines of the numbers over the bars, the bars, and the foot of their scales
ROWS = ((82, 100, 137), (268, 286, 323))
VALUE, SPEED, TEMPERATURE = 92, 168, 54
FULL = {"coolant": (752, 336), "oil": (886, 336)}
SPLIT = {"coolant": (404, 268), "oil": (548, 268)}


def backdrop(width, spots, speed):
    image = Image.new("RGBA", (width, 374))
    for (_, top, _), bar in zip(ROWS, (RPM_BAR, NM_BAR)):
        image.alpha_composite(bar.track(), (LEFT, top))
    for name, (x, baseline) in spots.items():
        caption(image, name.upper(), x, baseline - 56, 20)
    if width == 1024:
        hairline(image, 736, 14, 708, 356)
        caption(image, speed.upper(), 870, 200, 26, "m")
        stripes(image, 821, 218)
    else:
        write(image, speed, 612, ROWS[0][0], 26)
    return flat(image, 128)


def rpm_numbers(limit):
    last = limit // 1000
    return RPM_BAR.numbers([(str(i), i / last) for i in range(last+1)])


# in pound-feet the bar keeps its Nm limit and the numbers stand where their lb-ft values fall
def torque_numbers(limit, pound_feet=False):
    end, step = (limit * LB_FT, 100) if pound_feet else (limit, NM_STEPS[limit])
    return NM_BAR.numbers([(str(value), value / end) for value in range(0, int(end)+1, step)])


# units behind 1 to `counts` characters, unit by unit in images of one size; an image starts behind the first character
def unit(texts, size, text_size, counts):
    texts = (texts,) if isinstance(texts, str) else texts
    width = (counts-1) * cell(size) + round(max(text_width(text, text_size) for text in texts)) + 18
    for text in texts:
        for count in range(1, counts+1):
            image = Image.new("RGBA", (width, 30))
            write(image, text, (count-1) * cell(size) + 10, 24, text_size)
            yield flat(image, 24)
