# SPDX-License-Identifier: GPL-3.0-only
# slanted numbers for Health, with the sign and decimal point on the leading digit
from PIL import Image

from slanted import LIGHT, cell, flat, numerals, write


def glyph(size, text, x, color, shape, anchor="r"):
    image = Image.new("RGBA", shape)
    write(image, text, x, shape[1]-4, size, color, "Bold", anchor=anchor)
    return flat(image, 12)


def actual(color):
    for text in "0123456789− ":
        yield glyph(54, text, 59, color, (82, 48))
    yield glyph(54, "n/a", 46, color, (82, 48), "m")
    for pattern, shift in (("{}.", 0), ("−{}.", 11), ("{}", -cell(54)//2), ("{}", 11)):
        for digit in range(10):
            x = 59 + shift
            yield glyph(54, pattern.format(digit), x, color, (82, 48))


# two models share a baseline: the signed prefix ends where the final pair begins
def small(color):
    for text in "0123456789 −":
        yield glyph(28, text, 38, color, (58, 28))
    for pattern in ("−{}", "{}.", "−{}."):
        for digit in range(10):
            yield glyph(28, pattern.format(digit), 38, color, (58, 28))
    for text in ("−", "n/a"):
        yield glyph(28, text, 19, color, (58, 28), "m")
    for i in range(10):
        yield glyph(28, str(i), 12, color, (58, 28), "l")
    for i in range(100):
        yield glyph(28, f"{i:02}", 12, color, (58, 28), "l")
    for hundreds in range(10, 30):
        yield glyph(28, str(hundreds), 38, color, (58, 28))


def degrees(color):
    yield from numerals(54, color)
    yield glyph(54, "n", 30, color, (cell(54)+12, 44))
    yield glyph(48, "/", 30, color, (cell(54)+12, 44))
    yield glyph(54, "a", 30, color, (cell(54)+12, 44))


def ceiling():
    for text in ("", "MAX"):
        yield glyph(17, text, 2, LIGHT, (40, 20), "l")
