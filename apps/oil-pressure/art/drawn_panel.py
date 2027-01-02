# SPDX-License-Identifier: GPL-3.0-only
# the parts and models that M Gauges and M Bars share; ../oil/drawn.hpp has the same order
from pathlib import Path

from PIL import Image

from column import LEFT, add_column, backdrop
from numbers_row import BLANK, row
from sport_panel import Panel
from dial import BLADES
from draw import GRAY, WHITE
from slanted import flat, text_width, write
from words import slanted

PAGE = Path(__file__).resolve().parents[1] / "page/template.xml"
PANELS, COLUMNS, WORDS, NOW, EXTREMES = 55000, 55002, 55004, 55080, 55100
SECTORS, STATES = 8, 8
TARGETS = 55400  # bar, then psi, then a dash
AFTER_CAPTION = 100  # from where the word "TARGET" begins to its number
BAR = "0.00"
UNITS = (("bar", (0, 2, 4, 6, 8)), ("psi", (0, 30, 60, 90, 120)))


# the number and unit after the word "TARGET", which is part of the backdrop
def aim_words(value, unit):
    image = Image.new("RGBA", (120, 40))
    write(image, value, 2, 31, 32, WHITE, "Bold")
    write(image, unit, 2 + text_width(value, 32, "Bold") + 8, 31, 20, GRAY)
    return flat(image, 12)


def aim_images():
    yield from (aim_words(f"{v / 10:.1f}", "bar") for v in range(81))
    yield from (aim_words(str(v), "psi") for v in range(121))
    yield flat(aim_words("-", ""), 12)


class DrawnPanel(Panel):
    def __init__(self):
        super().__init__(PAGE)

    # beside the split screen the left side keeps its place
    def both(self, model, image, x, y):
        self.place(model, image, x, y)
        self.move([model], 0, 0)

    # four cells for bar and three for psi, of which one row is blank
    def pressure(self, model, base, glyphs, right, psi_right, baseline):
        end = row(self, model, base, glyphs, right, baseline, BAR)
        end = row(self, end, base, glyphs, psi_right, baseline, "000", BLANK)
        self.move(range(model, end), 0, 0)

    # backdrops: one for bar and one for psi; words: the width and both sizes of the state
    def frame(self, backdrops, words, spot):
        self.add(PANELS, backdrops)
        self.add(COLUMNS, map(backdrop, (False, True)))
        self.add(WORDS, slanted(*words))
        self.both(200, PANELS, 0, 0)
        self.place(201, COLUMNS, LEFT, 0)
        self.both(202, WORDS, *spot)
        add_column(self, 232)

    def level(self, base, shape, spot):
        self.add(base, shape.states())
        for i in range(SECTORS):
            x, y = shape.box(i)[:2]
            self.both(203 + i, base + STATES * i, spot[0] + x, spot[1] + y)

    # above the level, per sector: nothing, then one of its blades in red; tile draws blade i on the whole level
    def aim(self, base, shape, tile, spot, words):
        def states():
            for sector in range(SECTORS):
                box = shape.box(sector)
                yield Image.new("RGBA", (box[2] - box[0], box[3] - box[1]))
                for i in range(sector * BLADES, (sector + 1) * BLADES):
                    yield flat(tile(i).crop(box))

        self.add(TARGETS, aim_images())
        self.both(251, TARGETS + 202, words[0] + AFTER_CAPTION, words[1])
        first = base + SECTORS * STATES
        self.add(first, states())
        for i in range(SECTORS):
            x, y = shape.box(i)[:2]
            self.both(252 + i, first + (BLADES + 1) * i, spot[0] + x, spot[1] + y)

    def pressures(self, now, extremes, places):
        self.add(NOW, now.images())
        self.add(EXTREMES, extremes.images())
        for i, place in enumerate(places):
            self.pressure(211 + 7 * i, EXTREMES if i else NOW, extremes if i else now, *place)
