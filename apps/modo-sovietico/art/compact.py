# SPDX-License-Identifier: GPL-3.0-only
# numbers in two images, the last digits in one and what stands before them in the other, so that a page of 60 images
# has room for all; ../drawn/compact.hpp chooses from the sets in the same order
from PIL import Image

from looks import stencil
from numbers_row import BLANK, DASH

MISSING, NOTHING, LEADS = 121, 123, 31
MINUS = "\u2212"


class Compact:
    def __init__(self, glyphs):
        self.glyphs, self.known = glyphs, {}

    def mark(self, char):
        if char not in self.known:
            self.known[char] = self.glyphs.mark(char, "." if char == "." else "0")
        return self.known[char]

    # the text at the right end of an image with room for so many digits and a point
    def cell(self, text, digits, point):
        margin = self.glyphs.margin
        width = digits * self.glyphs.cell + point * self.glyphs.narrow + 2 * margin
        image, x = Image.new("RGBA", (width, self.glyphs.height)), width - margin
        for char in reversed(text):
            mark = self.mark(char)
            x -= mark.width - 2 * margin
            image.alpha_composite(mark, (x - margin, 0))
        return stencil(image, self.glyphs.color)

    # whole numbers and hundredths up to so many hundreds; the last images are for a signed set only
    def numbers(self, hundreds=LEADS - 1, signed=False):
        last = [f"{i:02}" for i in range(100)] + [sign + str(i) for sign in ("", MINUS) for i in range(10)]
        for text in last + ["", MINUS, "/a"]:
            yield self.cell(text, 2, False)
        before = ["", MINUS, "n"] + [f"{sign}{i}." for sign in ("", MINUS) for i in range(10)]
        before += [f"{MINUS}{i}" for i in range(10)] + [str(i) for i in range(hundreds + 1)]
        for text in before:
            yield self.cell(text, 2, True)
        if signed:
            for i in range(10):
                yield self.cell(f"+{i}", 2, False)
            for text in ["+"] + [f"+{i}." for i in range(10)] + [f"+{i}" for i in range(10)]:
                yield self.cell(text, 2, True)

    # the last digit, then up to 15 whole bar with a point or the tens of up to 219 psi
    def pressures(self):
        for text in [*map(str, range(10)), MINUS]:
            yield self.cell(text, 1, False)
        for text in ["", *(f"{i}." for i in range(16)), *map(str, range(1, 22))]:
            yield self.cell(text, 2, True)

    # both images of a number whose digits end at right, as a page without readings shows them
    def place(self, panel, model, base, right, baseline, digits=2, empty=(MISSING, NOTHING)):
        margin, top = self.glyphs.margin, baseline - self.glyphs.height + 4
        for index, last in enumerate(empty):
            x = right - digits * self.glyphs.cell - margin
            if index:
                x -= 2 * self.glyphs.cell + self.glyphs.narrow
            panel.both(model + index, base + last, x, top)

    def place_pressure(self, panel, model, base, right, baseline):
        self.place(panel, model, base, right, baseline, 1, (DASH, BLANK))
