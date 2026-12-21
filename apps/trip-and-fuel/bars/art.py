# SPDX-License-Identifier: GPL-3.0-only
# the Trip and Fuel tracks, scales, units and fractional digits
from PIL import Image, ImageDraw

from band import Band
from draw import WHITE
from slanted import MARGIN, RED, caption, cell, flat, hairline, text_width, write
from split_screen import WIDTH

TANK = Band(384, 26, sectors=6)
RATE = Band(676, 26)
RANGE, LEVEL, NOW, TRIP, SIDE = 112, 40, 64, 48, 56
GALLONS = (4.54609, 3.785411784)
ECONOMY = (282.481, 235.215, 100)


def backdrop():
    image = Image.new("RGBA", (WIDTH, 374))
    caption(image, "RANGE", 8, 26, 23)
    image.alpha_composite(TANK.track(), (292, 60))
    hairline(image, 10, 146, 680, 146, 70)
    caption(image, "CONSUMPTION NOW", 8, 184, 20)
    image.alpha_composite(RATE.track(), (4, 216))
    for x, name in ((8, "AVERAGE"), (240, "SPEED"), (472, "TRIP")):
        caption(image, name, x, 306, 18)
    return flat(image, 128)


def side(unit):
    image = Image.new("RGBA", (1024 - WIDTH, 374))
    hairline(image, 52, 14, 22, 356, 90)
    for y, name in ((86, "OUTSIDE"), (198, "BATTERY"), (310, "CABIN")):
        caption(image, name, 62, y, 21)
        write(image, "%" if y == 198 else unit, 280, y, 26)
        if y != 310:
            hairline(image, 54, y+40, 316, y+40, 60)
    return flat(image, 64)


def tank():
    for gallon in (1, *GALLONS):
        image = Image.new("RGBA", (TANK.width, 116))
        label = "80 L" if gallon == 1 else f"{80 / gallon:.1f} GAL"
        caption(image, "TANK " + label, 8, 26, 20)
        step = 20 if gallon == 1 else 5
        marks = [(str(i), i*gallon/80) for i in range(0, int(80/gallon)+1, step)]
        image.alpha_composite(TANK.numbers(marks, 16), (0, 93))
        yield flat(image, 48)


def reserve():
    image = Image.new("RGBA", (112, 30))
    yield image.copy()
    caption(image, "RESERVE", 0, 24, 20, color=RED)
    yield flat(image)


def rates():
    for i, unit in enumerate(("L/100 KM", "MPG", "MPG", "KM/L", "L/H", "GAL/H", "GAL/H")):
        image = Image.new("RGBA", (RATE.width, 92))
        caption(image, unit, 578, 24, 20)
        marks = [(str(v), v/20) for v in range(0, 21, 5)]
        if 1 <= i <= 3:
            factor = ECONOMY[i-1]
            marks = [(f"{factor/v:.1f}".removesuffix(".0") if i == 3 else str(round(factor/v)), v/20)
                     for v in range(5, 21, 5)]
        elif i >= 5:
            marks = [(f"{v/GALLONS[i-5]:.1f}", v/20) for v in range(0, 21, 5)]
        image.alpha_composite(RATE.numbers(marks, 16), (0, 71))
        yield flat(image, 48)


def average_marks():
    yield Image.new("RGBA", (RATE.width, 5))
    for n in range(RATE.count+1):
        image = Image.new("RGBA", (RATE.width, 5))
        x = max(4, round(RATE.pitch*n))
        ImageDraw.Draw(image).polygon([(x, 0), (x-4, 4), (x+4, 4)], WHITE)
        yield image


def fraction_width(size):
    return round(text_width(".", size, "Bold")) + cell(size)


def fractions(size, color=WHITE, places=1):
    width = fraction_width(size) + (places-1)*cell(size) + 2*MARGIN
    for place in range(places):
        for digit in range(10):
            image = Image.new("RGBA", (width, round(size*.82)))
            x = MARGIN + place*cell(size) - size*.055
            write(image, "." + str(digit), x, image.height-4, size, color, "Bold")
            yield flat(image, 24)
    yield Image.new("RGBA", image.size)


def labels(texts, offsets, font_size=20):
    width = max(offsets) + round(max(text_width(t, font_size, spacing=1.6) for t in texts)) + 16
    for text in texts:
        for offset in offsets:
            image = Image.new("RGBA", (width, 34))
            caption(image, text, offset+10, 28, font_size)
            yield flat(image, 24)
