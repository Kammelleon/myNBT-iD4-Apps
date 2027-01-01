# SPDX-License-Identifier: GPL-3.0-only
# the left side of M Gauges: a large dial of the oil pressure and a small one for each comparison
from PIL import Image, ImageDraw

from dial import START, SWEEP, Dial
from draw import WHITE
from looks import MARK_STEPS, STEPS, Slanted, stencil, tinted
from slanted import cool, stripes

LOOK = Slanted()
CENTER, TOP = (124, 106), (20, 2)
DIAL = Dial(208, color=cool)
UNITS = (("BAR", (0, 2, 4, 6, 8)), ("PSI", (0, 30, 60, 90, 120)))
EXTREMES = (("LOWEST", 8, 106), ("HIGHEST", 132, 238))  # the caption's left end and where the digits end
EXTREME_BASELINE = 246

SIZE, RING_TOP, FIRST, PITCH = 142, 26, 262, 142
RING = Dial(SIZE, sectors=STEPS // 6, color=cool)
ROWS = (("BOOST", ("0", "2")), ("RAIL", ("0", "200")), ("LAMBDA", ("0.6", "1.4")))
BOOST_PSI = "0", "29"
TARGET, DIFFERENCE = 200, 228


def backdrop(psi):
    image = Image.new("RGBA", (690, 256))
    unit, marks = UNITS[psi]
    image.alpha_composite(DIAL.ring(), TOP)
    image.alpha_composite(DIAL.numbers([(str(mark), i / 4) for i, mark in enumerate(marks)], 14), TOP)
    LOOK.text(image, unit, CENTER[0] - 2, 142, 16, "m")
    LOOK.text(image, "OIL PRESSURE", CENTER[0], 196, 16, "m")
    for name, left, _ in EXTREMES:
        LOOK.text(image, name, left, EXTREME_BASELINE - 2, 13)
    stripes(image, 264, 7)
    for i, (name, ends) in enumerate(ROWS):
        left = FIRST + PITCH * i
        middle = left + SIZE // 2
        image.alpha_composite(RING.ring(), (left, RING_TOP))
        if i < 2:
            LOOK.text(image, "BAR" if i else unit, middle - 2, RING_TOP + 104, 14, "m")
        LOOK.text(image, name, middle, RING_TOP + 128, 15, "m")
        for side, text in zip((-1, 1), BOOST_PSI if psi and not i else ends):
            LOOK.text(image, text, middle + side * 44, RING_TOP + 144, 13, "m", spacing=.6)
        LOOK.text(image, "TARGET", left + 8, TARGET, 14)
        LOOK.text(image, "DIFF", left + 8, DIFFERENCE, 14)
    return image


# the lit blades for each step; neighbours in threes share a colour
def rings():
    places = [(RING.blade(i, 4, 4, 1), cool((i // 3 * 3 + 1) / (STEPS - 1))) for i in range(STEPS)]
    for count in range(STEPS + 1):
        lit = RING.large()
        for i in range(count):
            ImageDraw.Draw(lit).polygon(RING.blade(i), WHITE)
        yield tinted(RING.reduced(lit), places)


# the target as a white triangle that points from the rim into the blades
def pointers():
    yield stencil(Image.new("RGBA", (SIZE, SIZE)), WHITE)
    for step in range(MARK_STEPS + 1):
        angle, image = START - step * SWEEP / MARK_STEPS, RING.large()
        points = [RING.at(RING.outer + 6, angle + turn) for turn in (-6, 6)] + [RING.at(RING.inner + 2, angle)]
        ImageDraw.Draw(image).polygon(points, WHITE)
        yield stencil(RING.reduced(image), WHITE)
