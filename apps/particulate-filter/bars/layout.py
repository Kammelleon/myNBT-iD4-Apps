# SPDX-License-Identifier: GPL-3.0-only
# the filter in section with each reading where it is measured; beside the split screen without the column on its right
from pathlib import Path

from popup import add_popup
from art import backdrop
from column import LEFT, add_column, backdrop as right_backdrop
from cutaway import COOL, HOT, SLICES, STEPS, Cutaway
from numbers_row import CLOCK, TENTHS, Glyphs, row
from sport_panel import Panel as SportPanel
from words import FIRE, slanted

ART = Path(__file__).resolve().parents[1] / "art"
WIDE, SMALL = Glyphs(46), Glyphs(27)
SPOT = 28, 62  # of the filter


class Panel(SportPanel):
    def __init__(self):
        super().__init__(Path(__file__).resolve().parents[1] / "page/template.xml")

    # beside the split screen everything keeps its place
    def both(self, model, image, x, y):
        self.place(model, image, x, y)
        self.move([model], 0, 0)

    def numbers(self, model, base, glyphs, right, baseline, kinds="0000", **first):
        after = row(self, model, base, glyphs, right, baseline, kinds, **first)
        self.move(range(model, after), 0, 0)

    def generate(self, target):
        cutaway = Cutaway(ART / "filter.png", ART / "glow.png")
        self.add(55000, map(backdrop, (False, True)))
        self.add(55002, map(right_backdrop, (False, True)))
        self.add(55004, slanted(330, 27, 21))
        self.add(55016, SMALL.images())
        self.add(55032, WIDE.images())
        self.add(55048, Glyphs(46, FIRE).images())
        self.add(55170, [cutaway.picture])
        self.add(55180, cutaway.states(COOL))
        self.add(55216, cutaway.states(HOT))
        self.both(209, 55170, *SPOT)
        for i in range(SLICES):
            left, top, _, _ = cutaway.box(i)
            self.both(210 + i, 55180 + (STEPS + 2) * i, SPOT[0] + left, SPOT[1] + top)
        self.both(200, 55000, 0, 0)
        self.place(201, 55002, LEFT, 0)
        self.both(202, 55004, 116, 0)
        self.numbers(203, 55016, SMALL, 376, 27, CLOCK, first=11)
        self.numbers(216, 55032, WIDE, 102, 128)
        self.numbers(220, 55032, WIDE, 666, 104, TENTHS)
        self.numbers(225, 55032, WIDE, 544, 362)
        add_column(self, 229, 55032, WIDE)
        add_popup(self.tree.getroot())
        return self.save(target)
