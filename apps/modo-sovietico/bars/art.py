# SPDX-License-Identifier: GPL-3.0-only
# the left side of M Bars: one long bar of the oil pressure and a row for each comparison
from PIL import Image

from band import Band
from looks import Slanted
from shared_parts import scale
from slanted import cool, hairline, stripes

LOOK = Slanted()
LEFT, RIGHT = 10, 684
SPOT, BASELINE = (8, 52), 44
BAND = Band(676, 20, color=cool)
UNITS = (("BAR", (0, 2, 4, 6, 8)), ("PSI", (0, 30, 60, 90, 120)))
NOW_RIGHT = 256
EXTREMES = (("LOWEST", 330, 444), ("HIGHEST", 524, 644))  # the caption's left end and where the digits end

ROWS = (("BOOST", ("0", "1", "2")), ("RAIL", ("0", "100", "200")), ("LAMBDA", ("0.6", "1", "1.4")))
BOOST_PSI = "0", "14.5", "29"
FIRST, PITCH, ACTUAL, BAR_LEFT, CAPTIONS = 136, 52, 220, 262, 544
BAR = 268, 18


def backdrop(psi):
    image = Image.new("RGBA", (690, 256))
    unit, marks = UNITS[psi]
    stripes(image, LEFT, 7)
    LOOK.text(image, "OIL PRESSURE", LEFT, BASELINE, 17)
    LOOK.text(image, unit, NOW_RIGHT + 8, BASELINE, 18)
    for name, left, right in EXTREMES:
        LOOK.text(image, name, left, BASELINE, 14)
        LOOK.text(image, unit, right + 6, BASELINE, 14)
    image.alpha_composite(BAND.track(), SPOT)
    image.alpha_composite(BAND.numbers([(str(mark), i / 4) for i, mark in enumerate(marks)], 14), (SPOT[0], 72))
    hairline(image, 6, 97, 684, 97, 70)
    for i, (name, ends) in enumerate(ROWS):
        y = FIRST + PITCH * i
        LOOK.text(image, name, LEFT, y, 15)
        if i < 2:
            LOOK.text(image, "BAR" if i else unit, ACTUAL + 6, y, 15)
        image.alpha_composite(LOOK.track(*BAR), (BAR_LEFT, y - 22))
        scale(LOOK, image, zip(BOOST_PSI if psi and not i else ends, (0, .5, 1)), BAR_LEFT, BAR[0], y + 12, 13)
        LOOK.text(image, "TARGET", CAPTIONS, y - 12, 14)
        LOOK.text(image, "DIFF", CAPTIONS, y + 11, 14)
    return image
