# SPDX-License-Identifier: GPL-3.0-only
# the dial with the filter's face in it and two large readings; beside the split screen without the column on the right
from pathlib import Path

from popup import add_popup
from art import DIAL, RADIUS, ROOM, at_center, backdrop, lights
from column import LEFT, add_column, backdrop as right_backdrop
from numbers_row import CLOCK, SIZE, TENTHS, Glyphs, row
from sport_panel import Panel as SportPanel
from words import FIRE, slanted

STATES = 8  # of a sector of the dial
SOOT, DROP, EXHAUST, WIDE, CLOCK_SIZE = Glyphs(86), Glyphs(54), Glyphs(34), Glyphs(46), Glyphs(34)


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
        self.add(55000, map(backdrop, (False, True)))
        self.add(55002, map(right_backdrop, (False, True)))
        self.add(55004, slanted(296, 32, 19))
        self.add(55016, CLOCK_SIZE.images())
        self.add(55032, WIDE.images())
        for i, glyphs in enumerate((SOOT, DROP, EXHAUST, Glyphs(34, FIRE))):
            self.add(55250 + SIZE * i, glyphs.images())
        self.add(55170, DIAL.states())
        self.add(55320, lights())
        self.both(200, 55000, 0, 0)
        self.place(201, 55002, LEFT, 0)
        left, top = at_center(DIAL.size)
        for i in range(DIAL.sectors):
            x, y, _, _ = DIAL.box(i)
            self.both(209 + i, 55170 + STATES * i, left + x, top + y)
        self.both(217, 55320, *at_center(2 * (RADIUS + ROOM)))
        self.both(202, 55004, 388, 32)
        self.numbers(203, 55016, CLOCK_SIZE, 672, 64, CLOCK, first=11)
        self.numbers(218, 55282, EXHAUST, 194, 370)
        self.numbers(222, 55250, SOOT, 644, 196, TENTHS)
        self.numbers(227, 55266, DROP, 620, 326)
        add_column(self, 231, 55032, WIDE)
        add_popup(self.tree.getroot())
        return self.save(target)
