# SPDX-License-Identifier: GPL-3.0-only
# a thin horizontal bar of slanted blades, cut into the same sectors and states as a dial (dial.py, dial.hpp)
from PIL import Image, ImageDraw

from dial import BLADES, DARK, DARK_RED, MARK_RED, SECTORS
from draw import SCALE, WHITE
from slanted import FINE, flat, m_color, text_width, write

LEAN, FILL = .6, .7


class Band:
    # red: the first blade of the red zone, or None; color: of a blade by its place from 0 to 1
    def __init__(self, width, height, red=None, sectors=SECTORS, color=m_color):
        self.sectors, self.count, self.color = sectors, sectors * BLADES, color
        self.width, self.height, self.red = width, height, red
        self.span = width - height * LEAN
        self.pitch = self.span / self.count

    def blade(self, i):
        left, right, lean = i * self.pitch, (i + FILL) * self.pitch, self.height * LEAN
        points = ((left+lean, 0), (right+lean, 0), (right, self.height), (left, self.height))
        return [(x * FINE, y * FINE) for x, y in points]

    def drawn(self, colors):
        image = Image.new("RGBA", (self.width * FINE, self.height * FINE))
        for i, color in colors:
            ImageDraw.Draw(image).polygon(self.blade(i), color)
        return image.resize((self.width, self.height), Image.Resampling.LANCZOS)

    def track(self):
        return self.drawn((i, DARK_RED if self.red is not None and i >= self.red else DARK) for i in range(self.count))

    # marks: the text and the place of each number from 0 to 1, under the foot of its blade and kept inside the bar
    def numbers(self, marks, size=17):
        image = Image.new("RGBA", (self.width, 22))
        for text, place in marks:
            half = text_width(text, size, spacing=1) / 2 + 2
            x = min(max(self.span * place, half), self.width - half)
            hot = self.red is not None and place * self.count >= self.red - .5
            write(image, text, x, 17, size, MARK_RED if hot else SCALE, spacing=1, anchor="m")
        return flat(image, 24)

    def box(self, sector):
        left, right = sector * BLADES * self.pitch, ((sector+1) * BLADES - 1 + FILL) * self.pitch
        return max(0, int(left) - 1), 0, min(self.width, int(right + self.height * LEAN) + 2), self.height

    # per sector: dark, the white leading blade on each of its blades, all lit with the leading one further on
    def states(self):
        for sector in range(self.sectors):
            first, box = sector * BLADES, self.box(sector)
            yield Image.new("RGBA", (box[2]-box[0], box[3]))
            for lit in range(1, BLADES+2):
                colors = [(i, self.color(i / (self.count-1))) for i in range(first, first + min(lit, BLADES))]
                if lit <= BLADES:
                    colors[-1] = colors[-1][0], WHITE
                yield flat(self.drawn(colors).crop(box))
