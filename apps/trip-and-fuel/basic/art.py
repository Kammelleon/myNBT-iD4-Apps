# SPDX-License-Identifier: GPL-3.0-only
# backdrops, digits and bar fills for Trip and Fuel

from PIL import Image, ImageDraw

from draw import frame, font, glyphs, label, split_frame, track, WHITE, LIGHT, RED


def backdrop():
    image = frame()
    label(image, "FUEL AND TRIP", 146, 16, 20, 3)
    label(image, "CONSUMPTION NOW", 18, 78, 20, 3)
    label(image, "TANK", 18, 187, 20, 3)
    label(image, "RANGE", 466, 187, 20, 3)
    for x, name in [(18, "AVERAGE"), (264, "AVERAGE SPEED"), (508, "DISTANCE")]:
        label(image, name, x, 292, 18, 3)
    for y, name in [(78, "OUTSIDE"), (194, "BATTERY"), (310, "CABIN")]:
        label(image, name, 763, y, 18, 3)
    label(image, "%", 1003, 194, 20)
    return image


def split_backdrop():
    image = split_frame()
    label(image, "CONSUMPTION NOW", 18, 78, 20, 3)
    label(image, "TANK", 18, 195, 20, 3)
    label(image, "RANGE", 400, 195, 20, 3)
    label(image, "AVERAGE", 18, 340, 18, 3)
    label(image, "DISTANCE", 345, 340, 18, 3)
    return image


def digits(width, size, color):
    for image in glyphs(width, size):
        tint = Image.new("RGBA", image.size, color)
        tint.putalpha(image.getchannel("A"))
        yield tint
    for char in "0123456789 ":
        image = Image.new("RGBA", (width+size//4, size))
        if char != " ":
            ImageDraw.Draw(image).text((0, size-4), "."+char, color, font=font(size, "Bold"), anchor="ls")
        yield image


def captions(width, items, size=17, spacing=2):
    for text, color in items:
        image = Image.new("RGBA", (width, 25))
        label(image, text, 0, 21, size, spacing, color)
        yield image


def prefix(image, source, count):
    if not count:
        return image
    mask = Image.new("1", image.size)
    x = round((image.width-2)/40*count) - 2
    ImageDraw.Draw(mask).polygon([(0, 0), (x+5, 0), (x, 19), (0, 19)], 1)
    return Image.composite(source, image, mask)


def tank(width=682):
    dark = list(track(["#3a1216"]*5 + [WHITE]*35, width, 20, 5, 3))[5]
    for level, image in enumerate(track([RED]*5 + [WHITE]*35, width, 20, 5, 3)):
        yield prefix(dark, image, level) if level < 5 else image


def consumption():
    blue = list(track([LIGHT]*40, 682, 20, 5, 3))[-1]
    for lit, image in enumerate(track([WHITE]*40, 682, 20, 5, 3)):
        yield image
        for count in range(1, lit+1):
            yield prefix(image, blue, count)
