# SPDX-License-Identifier: GPL-3.0-only
# two rows of blades with separate numbers for the four combinations of pressure and torque units
from PIL import Image

from band import Band
from draw import WHITE
from slanted import MARGIN, caption, cell, flat, numerals, write

SIZE = 104
PITCH = cell(SIZE)
DOT = 20
BARS = (Band(1010, 32, red=40), Band(676, 32, red=40))
BOOST = (("0", "0.5", "1", "1.5", "2"), ("0", "7.3", "14.5", "21.8", "29"))
TORQUE = (("0", "100", "200", "300", "400", "500", "600", "700", "800"), ("0", "148", "295", "443", "590"))


def backdrop(width, pressure, psi, pound_feet):
    image = Image.new("RGBA", (width, 374))
    torque = Band(pressure.width, pressure.height)
    for i, (name, bar, scale) in enumerate((("BOOST", pressure, BOOST[psi]), ("TORQUE", torque, TORQUE[pound_feet]))):
        y = 188*i
        caption(image, name, bar.width, y+88, 30, "r")
        image.alpha_composite(bar.track(), (4, y+106))
        marks = [(text, k/(len(scale)-1)) for k, text in enumerate(scale)]
        image.alpha_composite(bar.numbers(marks, 18), (4, y+147))
    return flat(image, 128)


# the decimal point belongs to the preceding digit and shifts the following digits to the right
def digits():
    glyphs = list(numerals(SIZE))
    for group in range(3):
        for glyph in glyphs[:10 if group else 12]:
            image = Image.new("RGBA", (glyph.width+DOT, glyph.height))
            image.alpha_composite(glyph, (DOT if group == 2 else 0, 0))
            if group == 1:
                write(image, ".", MARGIN+PITCH+DOT/2, image.height-4, SIZE, WHITE, "Bold", anchor="m")
            yield flat(image, 32)


def units():
    for text in ("bar", "psi", "Nm", "lb-ft"):
        for count in range(1, 5):
            image = Image.new("RGBA", (270, 38))
            decimal = DOT if text in ("bar", "psi") and count > 1 else 0
            write(image, text, 12+(count-1)*PITCH+decimal, 28, 30)
            yield flat(image)
