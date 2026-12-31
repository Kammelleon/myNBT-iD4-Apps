# SPDX-License-Identifier: GPL-3.0-only
# backdrops, digits, units, the cost bar and the two buttons of Trip Cost
from PIL import Image, ImageDraw

from draw import GRAY, LIGHT, WHITE, drawn_width, font, frame, glyphs, label, split_frame, spread, track
import wording


def words(image, end):
    label(image, "TRIP COST", 146, 16, 20, 3)
    label(image, "THIS TRIP", 18, 104, 20, 3)
    label(image, "€", end - 18, 112, 40)
    label(image, "COST NOW", 18, 190, 20, 3)
    spread(image, ["0", "5", "10", "15", "20+"], 18, end, 245, 15, 1, False)
    label(image, "AVERAGE", 18, 300, 18, 3)
    label(image, "DISTANCE", 264, 300, 18, 3)
    return image


def backdrop():
    image = words(frame(), 700)
    label(image, "FUEL USED", 508, 300, 18, 3)
    for y, name, unit in ((40, "PER HOUR", "€"), (160, "FILL UP", "€"), (280, "PRICE", "€/L")):
        label(image, name, 763, y, 18, 3)
        label(image, unit, 920, y + 56, 20)
    return image


# the price takes the place of the fuel used, so the buttons show what they change
def split_backdrop():
    image = words(split_frame(), 662)
    label(image, "PRICE", 508, 300, 18, 3)
    label(image, "€/L", 612, 350, 20)
    return image


def digits(width, size, color=WHITE):
    for image in glyphs(width, size):
        tint = Image.new("RGBA", image.size, color)
        tint.putalpha(image.getchannel("A"))
        yield tint
    for char in "0123456789 ":
        image = Image.new("RGBA", (width + size//4, size))
        if char != " ":
            ImageDraw.Draw(image).text((0, size-4), "." + char, color, font=font(size, "Bold"), anchor="ls")
        yield image


def units(texts, room):
    for text in texts:
        image = Image.new("RGBA", (room, 25))
        assert wording.language or drawn_width(text, 20) <= room
        label(image, text, 0, 21, 20, 0, GRAY)
        yield image


def cost_bar(width):
    return track([LIGHT]*40, width, 20, 5, 3)


# a plus and a minus in a ring, drawn eight times as large
def buttons():
    for plus in (True, False):
        image = Image.new("RGBA", (52*8, 52*8))
        draw = ImageDraw.Draw(image)
        draw.ellipse([8*8, 8*8, 44*8, 44*8], outline=WHITE, width=28)
        draw.rectangle([17*8, 24*8, 35*8 - 1, 28*8 - 1], fill=WHITE)
        if plus:
            draw.rectangle([24*8, 17*8, 28*8 - 1, 35*8 - 1], fill=WHITE)
        yield image.resize((52, 52), Image.Resampling.BOX)
