# SPDX-License-Identifier: GPL-3.0-only
# rows of glyphs that change on their own. A set is ten digits, a dash and a blank, then a narrow point, blank and colon
# and a "more than" as wide as a digit; filter/filter_set.hpp chooses from it.
from PIL import Image, ImageDraw

from draw import WHITE, font
from slanted import MARGIN, cell, flat, numerals, write

DASH, BLANK, POINT, NARROW, COLON, MORE = range(10, 16)
SIZE = 16  # images of a set


class Glyphs:
    margin = MARGIN

    def __init__(self, size, color=WHITE):
        self.size, self.color, self.cell = size, color, cell(size)
        self.narrow = round(self.cell * .52)
        self.height = round(size * .82)

    def width(self, kind):
        return (self.narrow if kind in ".:" else self.cell) + 2 * self.margin

    def mark(self, text, kind):
        image = Image.new("RGBA", (self.width(kind), self.height))
        if text != " ":
            write(image, text, image.width / 2 - self.size * .055, self.height - 4, self.size, self.color, "Bold", anchor="m")
        return flat(image, 24)

    def images(self):
        yield from numerals(self.size, self.color)
        yield from (self.mark(text, kind) for text, kind in ((".", "."), (" ", "."), (":", "."), (">", "0")))


# the upright numerals of the Basic style
class Upright(Glyphs):
    margin = 0

    def __init__(self, size, color=WHITE):
        super().__init__(size, color)
        self.cell = round(font(size, "Bold").getlength("0")) + 1
        self.narrow, self.height = round(self.cell * .5), size

    def mark(self, text, kind):
        image = Image.new("RGBA", (self.width(kind), self.height))
        ImageDraw.Draw(image).text((image.width // 2, self.height - 4), text, self.color, font=font(self.size, "Bold"),
                                   anchor="ms")
        return image

    def images(self):
        yield from (self.mark(text, "0") for text in "0123456789− ")
        yield from (self.mark(text, kind) for text, kind in ((".", "."), (" ", "."), (":", "."), (">", "0")))


# kinds: the cells from the right, 0 a digit, . or : a narrow mark, > the sign before a time. A row that is a value
# starts as a dash, a time starts empty. Returns the first model after the row.
def row(panel, model, base, glyphs, right, baseline, kinds="0000", first=DASH):
    x = right
    for i, kind in enumerate(kinds):
        x -= glyphs.width(kind) - 2 * glyphs.margin
        image = NARROW if kind in ".:" else first if i == 0 else BLANK
        panel.place(model + i, base + image, x - glyphs.margin, baseline - glyphs.height + 4)
    return model + len(kinds)


TENTHS, CLOCK = "0.000", "00:00>"
