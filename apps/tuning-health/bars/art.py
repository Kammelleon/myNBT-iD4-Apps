# SPDX-License-Identifier: GPL-3.0-only
# comparison scales, decimal glyphs and the target line shared by the three readings
from PIL import Image, ImageDraw

from band import Band
from draw import WHITE
from slanted import FINE, LIGHT, MARGIN, RED, caption, cell, cool, flat, hairline, write

BAR = Band(394, 28, sectors=6, color=cool)
LEFT = 196
ROWS = (("BOOST", ("0", "1", "2")), ("RAIL", ("0", "100", "200")), ("LAMBDA", ("0.6", "1", "1.4")))
ACTUAL, SMALL, TEMP = 60, 34, 54


def backdrop(width, psi, fahrenheit):
    image = Image.new("RGBA", (width, 374))
    for i, (name, scale) in enumerate(ROWS):
        y = 32 + 122*i
        caption(image, name, 10, y, 23)
        if i < 2:
            write(image, "psi" if not i and psi else "bar", 146, y+60, 23)
            hairline(image, 10, y+85, 680, y+85, 60)
        if not i and psi:
            scale = ("0", "14.5", "29")
        image.alpha_composite(BAR.track(), (LEFT, y+10))
        image.alpha_composite(BAR.numbers([(s, k/2) for k, s in enumerate(scale)], 16), (LEFT, y+45))
        caption(image, "TARGET", 678, y+8, 17, "r")
    if width == 1024:
        hairline(image, 742, 14, 712, 356, 90)
        for i, name in enumerate(("CHARGE AIR", "OIL", "COOLANT")):
            y = 86+112*i
            caption(image, name, 756, y, 21)
            write(image, "°F" if fahrenheit else "°C", 970, y, 26)
            if i < 2:
                hairline(image, 744, y+40, 1006, y+40, 60)
    return flat(image, 128)


def glyphs(size, color=WHITE):
    pitch = cell(size)
    for i, char in enumerate("0123456789− +n/a0123456789"):
        image = Image.new("RGBA", (pitch+2*MARGIN+pitch//3, size))
        write(image, char, MARGIN+pitch/2-size*.055, size-6, size, color, "Bold", anchor="m")
        if i >= 16:
            write(image, ".", MARGIN+pitch+pitch/6, size-6, size, color, "Bold", anchor="m")
        yield flat(image, 24)


# one model per bar leaves room for all three signed differences
def levels():
    states = list(BAR.states())
    for lit in range(BAR.count+1):
        image = Image.new("RGBA", (BAR.width, BAR.height))
        for i in range(BAR.sectors):
            state = min(max(lit-6*i, 0), 7)
            image.alpha_composite(states[8*i+state], (BAR.box(i)[0], 0))
        yield flat(image, 64)


def markers():
    for k in range(-1, 101):
        image = Image.new("RGBA", ((BAR.width+16)*FINE, 44*FINE))
        if k >= 0:
            x = 8+BAR.span*k/100
            points = ((x+21, 0), (x+27, 0), (x+1, 44), (x-5, 44))
            ImageDraw.Draw(image).polygon([(u*FINE, v*FINE) for u, v in points], RED)
        yield flat(image.resize((BAR.width+16, 44), Image.Resampling.LANCZOS))


def ceiling():
    for text in ("", "MAX"):
        image = Image.new("RGBA", (50, 23))
        caption(image, text, 1, 18, 17, color=LIGHT)
        yield flat(image)
