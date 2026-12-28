# SPDX-License-Identifier: GPL-3.0-only
# how often the filter regenerates and three readings, which leave the page beside the split screen
from pathlib import Path

from popup import add_popup
from art import (FOOT, LEFT, PAST, PAST_LEVELS, SMALL_LEVELS, WAY_LEVELS, WAY_SPOT, column_left, columns, left_backdrop,
                 markers, right_backdrop, small, ways)
from numbers_row import CLOCK, TENTHS, Upright, row
from sport_panel import Panel as SportPanel
from words import FIRE, upright

SINCE, READING, PALE, CLOCK_SIZE = Upright(60), Upright(50), Upright(30, "#c9d0d8"), Upright(26)
WAYS, MARKS, COLUMNS, SMALLS = 55100, 55190, 55240, 55280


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

    def way(self):
        self.numbers(209, 55032, SINCE, 656, 66, "00000")
        self.both(214, WAYS, *WAY_SPOT)
        self.both(215, MARKS, WAY_SPOT[0] - 6, WAY_SPOT[1] - 6)
        self.numbers(216, 55080, PALE, 398, 130)

    # the oldest on the left; a number of three digits stands in the middle of its column
    def past(self):
        middle = (PAST + 3 * PALE.cell) // 2
        for i in range(4):
            left = column_left(3 - i)
            self.both(220 + 5 * i, COLUMNS, left, FOOT - self.images[COLUMNS].height)
            self.numbers(221 + 5 * i, 55080, PALE, left + middle, 220)
        self.both(240, COLUMNS + PAST_LEVELS + 1, column_left(4), FOOT - self.images[COLUMNS].height)

    def readings(self):
        for model, base, unit, y, kinds in ((241, 55048, 18, 72, TENTHS), (247, 55048, 26, 188, "0000"),
                                            (252, 55048, 48, 304, "0000")):
            after = row(self, model, base, READING, 1018 - unit, y, kinds)
            self.place(after, SMALLS, 763, y + 17)

    def generate(self, target):
        self.add(55000, map(left_backdrop, (False, True)))
        self.add(55002, map(right_backdrop, (False, True)))
        self.add(55004, upright(330, 26, 20))
        for base, glyphs in ((55016, CLOCK_SIZE), (55032, SINCE), (55048, READING), (55064, Upright(50, FIRE)), (55080, PALE)):
            self.add(base, glyphs.images())
        self.add(WAYS, ways())
        self.add(MARKS, markers())
        self.add(COLUMNS, columns())
        self.add(SMALLS, small())
        assert len(self.images) == 4+9+5*16 + 2*(WAY_LEVELS+1) + WAY_LEVELS+2 + 3*(PAST_LEVELS+1) + 2*(SMALL_LEVELS+1)
        self.both(200, 55000, 0, 0)
        self.place(201, 55002, LEFT, 0)
        self.both(202, 55004, 146, 0)
        self.numbers(203, 55016, CLOCK_SIZE, 400, 26, CLOCK, first=11)
        self.way()
        self.past()
        self.readings()
        add_popup(self.tree.getroot())
        return self.save(target)
