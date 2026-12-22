# SPDX-License-Identifier: GPL-3.0-only
# a dial of slanted blades; its ring is cut into sectors that change on their own, because an image
# of the whole ring for every value would not fit the 900 KB of a page. The states match dial.hpp.
import math

from PIL import Image, ImageDraw, ImageFilter

from draw import SCALE, WHITE
from slanted import FINE, flat, m_color, write

SECTORS, BLADES = 8, 6  # a smaller dial has fewer sectors, always of six blades
START, SWEEP = 225, 270
DARK, DARK_RED, MARK_RED = "#1b2028", "#3a1017", "#d9414b"


class Dial:
    # red: the first blade of the red zone, or None; color: of a blade by its place from 0 to 1
    def __init__(self, size, red=None, sectors=SECTORS, color=m_color):
        self.size, self.red, self.center = size, red, size / 2
        self.sectors, self.count, self.color = sectors, sectors * BLADES, color
        self.step = SWEEP / self.count
        self.outer = size / 2 - 7
        self.inner = self.outer * .83

    def at(self, radius, degrees):
        angle = math.radians(degrees)
        return ((self.center + radius * math.cos(angle)) * FINE, (self.center - radius * math.sin(angle)) * FINE)

    def blade(self, i, inner=0, outer=0, fill=.66, lean=2.6):
        a, low, high = START - i * self.step, self.inner - inner, self.outer + outer
        return [self.at(low, a), self.at(high, a-lean), self.at(high, a-lean-self.step*fill), self.at(low, a-self.step*fill)]

    def large(self):
        return Image.new("RGBA", (self.size * FINE,) * 2)

    def reduced(self, image):
        return image.resize((self.size,) * 2, Image.Resampling.LANCZOS)

    # both rims and the dark blades
    def ring(self):
        image = self.large()
        draw = ImageDraw.Draw(image)
        for radius, alpha in ((self.outer+5, 46), (self.inner-7, 26)):
            box = [(self.center - radius) * FINE] * 2 + [(self.center + radius) * FINE] * 2
            draw.arc(box, 360-START-3, 361-START+SWEEP, (255, 255, 255, alpha), 5)
        for i in range(self.count):
            draw.polygon(self.blade(i), DARK_RED if self.red is not None and i >= self.red else DARK)
        return self.reduced(image)

    # marks: the text and the place of each number, 0 at the first blade and 1 after the last
    def numbers(self, marks, size=18):
        image, radius = Image.new("RGBA", (self.size,) * 2), self.inner - 20
        for text, place in marks:
            angle = math.radians(START - SWEEP * place)
            hot = self.red is not None and place * self.count >= self.red - .5
            x, y = self.center + radius * math.cos(angle), self.center - radius * math.sin(angle)
            write(image, text, x-1, round(y + size/3), size, MARK_RED if hot else SCALE, anchor="m")
        return flat(image, 24)

    def box(self, sector):
        blades = range(sector * BLADES, (sector+1) * BLADES)
        points = [point for i in blades for point in self.blade(i, 8, 4, 1)]
        low = [max(0, int(min(axis) / FINE) - 5) for axis in zip(*points)]
        high = [min(self.size, int(max(axis) / FINE) + 6) for axis in zip(*points)]
        return *low, *high

    def lit(self, first, last, head):
        image = self.large()
        for i in range(first, last):
            ImageDraw.Draw(image).polygon(self.blade(i), self.color(i / (self.count-1)))
        if head:
            glow = self.large()
            ImageDraw.Draw(glow).polygon(self.blade(last-1, 4, 3, 1), (255, 255, 255, 150))
            blurred = self.reduced(glow).filter(ImageFilter.GaussianBlur(3)).resize(image.size)
            image = Image.alpha_composite(image, blurred)
            ImageDraw.Draw(image).polygon(self.blade(last-1, 7, 3, .8), WHITE)
        return self.reduced(image)

    # per sector: dark, the white leading blade on each of its blades, all lit with the leading one further on
    def states(self):
        for sector in range(self.sectors):
            first, box = sector * BLADES, self.box(sector)
            yield Image.new("RGBA", (box[2]-box[0], box[3]-box[1]))
            for lit in range(1, BLADES+1):
                yield flat(self.lit(first, first+lit, True).crop(box))
            yield flat(self.lit(first, first+BLADES, False).crop(box))
