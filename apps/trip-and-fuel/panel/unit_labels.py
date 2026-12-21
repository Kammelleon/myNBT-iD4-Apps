# SPDX-License-Identifier: GPL-3.0-only
# Trip and Fuel scales, captions and the average consumption marker
from PIL import Image, ImageDraw

from band import Band
from dial import DARK, DARK_RED, START, SWEEP, Dial
from slanted import LIGHT, RED, caption, cell, flat, hairline, m_color, stripes, write

DIAL = Dial(320)
TANK = Band(320, 24, sectors=6, color=lambda t: RED if t < .125 else m_color(t))
ECONOMY = ("L/100 KM", "MPG UK", "MPG US", "KM/L")
GALLONS = (4.54609, 3.785411784)


def backdrop(miles):
    image = Image.new("RGBA", (690, 374))
    image.alpha_composite(DIAL.ring(), (2, 26))
    track = TANK.drawn((i, DARK_RED if i < 5 else DARK) for i in range(TANK.count))
    image.alpha_composite(track, (352, 176))
    stripes(image, 356, 18)
    caption(image, "RANGE", 356, 62, 22)
    for x, name in ((356, "AVERAGE"), (466, "SPEED"), (552, "TRIP")):
        caption(image, name, x, 276, 18)
    caption(image, "MPH" if miles else "KM/H", 466, 352, 16)
    caption(image, "MI" if miles else "KM", 552, 352, 16)
    return flat(image, 128)


def climate(unit):
    image = Image.new("RGBA", (324, 374))
    hairline(image, 42, 20, 20, 350)
    for i, name in enumerate(("OUTSIDE", "BATTERY", "CABIN")):
        y = 96+100*i
        caption(image, name, 56, y, 22)
        write(image, "%" if i == 1 else unit, 276, y, 26)
        if i < 2:
            hairline(image, 52, y+36, 306, y+36, 60)
    return flat(image, 128)


def scales():
    for index, name in enumerate((*ECONOMY, "L/H", "GAL UK/H", "GAL US/H")):
        marks = [(str(i), i/20) for i in range(0, 21, 5)]
        if 1 <= index <= 3:
            factor = (282.481, 235.215, 100)[index-1]
            marks = [(f"{factor/i:.1f}".removesuffix(".0"), i/20) for i in range(5, 21, 5)]
        elif index >= 5:
            marks = [(str(i), i*GALLONS[index-5]/20) for i in range(5)]
        image = DIAL.numbers(marks)
        caption(image, name+" NOW", 160, 212, 19, "m")
        yield flat(image, 48)


def markers():
    yield DIAL.reduced(DIAL.large())
    for i in range(DIAL.count+1):
        angle = START - SWEEP * i / DIAL.count
        image = DIAL.large()
        points = [DIAL.at(159, angle+d) for d in (-2.5, 2.5)] + [DIAL.at(149, angle)]
        ImageDraw.Draw(image).polygon(points, LIGHT)
        yield flat(DIAL.reduced(image))


def fuel_labels():
    for name, capacity in zip(ECONOMY, ("80 L", "17.6 GAL UK", "21.1 GAL US", "80 L")):
        image = Image.new("RGBA", (160, 150))
        caption(image, "TANK "+capacity, 4, 20, 18)
        caption(image, name, 4, 146, 16)
        yield flat(image)


def range_units():
    for name in ("KM", "MI"):
        for digits in range(1, 5):
            image = Image.new("RGBA", (316, 32))
            caption(image, name, digits*cell(112)+16, 26, 28)
            yield flat(image)


def reserve():
    for name in ("", "RESERVE"):
        image = Image.new("RGBA", (100, 25))
        caption(image, name, 4, 20, 18, color=RED)
        yield flat(image)
