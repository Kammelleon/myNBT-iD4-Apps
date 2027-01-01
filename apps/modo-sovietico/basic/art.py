# SPDX-License-Identifier: GPL-3.0-only
# the left side of Basic: the dial of the oil pressure and the captions of the three comparisons
from PIL import Image

from dial import Dial
from looks import Basic
from shared_parts import scale
from slanted import cool, stripes

LOOK = Basic()
CENTER, TOP = (124, 106), (20, 2)
DIAL = Dial(208, color=cool)
UNITS = (("BAR", (0, 2, 4, 6, 8)), ("PSI", (0, 30, 60, 90, 120)))
EXTREMES = (("LOWEST", 8, 106), ("HIGHEST", 132, 238))  # the caption's left end and where the digits end
EXTREME_BASELINE = 246

ROWS = (("BOOST", ("0", "1", "2")), ("RAIL PRESSURE", ("0", "100", "200")), ("LAMBDA", ("0.6", "1", "1.4")))
BOOST_PSI = "0", "14.5", "29"
LEFT, ACTUAL, BAR_LEFT, RIGHT = 264, 344, 404, 684
FIRST, PITCH = 40, 78
BAR = RIGHT - BAR_LEFT, 18
DIFFERENCE = 572


def backdrop(psi):
    image = Image.new("RGBA", (690, 256))
    unit, marks = UNITS[psi]
    image.alpha_composite(DIAL.ring(), TOP)
    image.alpha_composite(DIAL.numbers([(str(mark), i / 4) for i, mark in enumerate(marks)], 14), TOP)
    LOOK.text(image, unit, CENTER[0], 142, 16, "m")
    LOOK.text(image, "OIL PRESSURE", CENTER[0], 196, 16, "m")
    for name, left, _ in EXTREMES:
        LOOK.text(image, name, left, EXTREME_BASELINE - 2, 13)
    stripes(image, LEFT, 7)
    for i, (name, ends) in enumerate(ROWS):
        y = FIRST + PITCH * i
        LOOK.text(image, name, LEFT, y, 14)
        if i < 2:
            LOOK.text(image, "BAR" if i else unit, ACTUAL + 8, y + 46, 16)
        LOOK.text(image, "TARGET", BAR_LEFT, y, 14)
        LOOK.text(image, "DIFF", DIFFERENCE, y, 14)
        scale(LOOK, image, zip(BOOST_PSI if psi and not i else ends, (0, .5, 1)), BAR_LEFT, BAR[0], y + 46)
    return image
