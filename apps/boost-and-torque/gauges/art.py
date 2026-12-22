# SPDX-License-Identifier: GPL-3.0-only
# the two dials, their unit scales and centered digits in both layouts

from PIL import Image

from dial import Dial
from draw import WHITE
from slanted import caption, cell, flat, numerals, stripes, write


def backdrop(dial, title, labels):
    image = dial.ring()
    small = dial.size < 344
    marks = [(label, i/(len(labels)-1)) for i, label in enumerate(labels)]
    scale = Dial(dial.size-16, red=dial.red, sectors=dial.sectors)
    image.alpha_composite(scale.numbers(marks, 16 if small else 20), (8, 8))
    if small:
        caption(image, title, dial.center, 164, 17, "m")
        stripes(image, 92, 196, 19, 5, 4)
    else:
        caption(image, title, 172, 230, 22, "m")
        stripes(image, 125, 266)
    return flat(image, 96 if small else 128)


# pad each cell for a decimal point so all pressure formats can share the same two centered rows
def glyphs(size, point):
    digits = list(numerals(size))
    pitch = cell(size)
    dot = Image.new("RGBA", digits[0].size)
    write(dot, ".", dot.width/2-3, dot.height-4, size, WHITE, "Bold", anchor="m")
    dot = flat(dot, 24)
    for group in range(3):
        for glyph in digits[:10 if group else 12]:
            image = Image.new("RGBA", (glyph.width+pitch//2, glyph.height))
            image.alpha_composite(glyph, (point if group == 2 else 0, 0))
            if group == 1:
                image.alpha_composite(dot, ((pitch+point+1)//2, 0))
            yield image
    dash = Image.new("RGBA", image.size)
    dash.alpha_composite(digits[10], (point//2, 0))
    yield dash
    for glyph in digits[:11]:
        image = Image.new("RGBA", dash.size)
        image.alpha_composite(glyph, (pitch//2, 0))
        yield image
