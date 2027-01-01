# SPDX-License-Identifier: GPL-3.0-only
# the charge and three readings, and beside them three more, which leave the page beside the split screen
from pathlib import Path

from art import LEFT, SMALL_LEVELS, WAY_LEVELS, WAY_SPOT, drains, left_backdrop, right_backdrop, small, ways
from numbers_row import Upright, row
from draw import GRAY
from sport_panel import Panel as SportPanel
from words import FIRE, upright

CHARGE, READING = Upright(60), Upright(50)
WAYS, SMALLS, DRAINS = 55100, 55190, 55230
AMPS, VOLTS = "0.0000", "0.00"


class Panel(SportPanel):
    def __init__(self):
        super().__init__(Path(__file__).resolve().parents[1] / "page/template.xml")

    # beside the split screen everything keeps its place
    def both(self, model, image, x, y):
        self.place(model, image, x, y)
        self.move([model], 0, 0)

    def numbers(self, model, base, glyphs, right, baseline, kinds="000"):
        after = row(self, model, base, glyphs, right, baseline, kinds)
        self.move(range(model, after), 0, 0)

    def readings(self):
        for model, y, kinds in ((220, 72, VOLTS), (225, 188, VOLTS), (230, 304, "000")):
            after = row(self, model, 55064, READING, 1000, y, kinds)
            self.place(after, SMALLS, 763, y + 17)

    def generate(self, target):
        self.add(55000, map(left_backdrop, (False, True)))
        self.add(55002, [right_backdrop()])
        self.add(55003, upright(330, 26, 20))
        for base, glyphs in ((55032, CHARGE), (55048, Upright(60, FIRE)), (55064, READING)):
            self.add(base, glyphs.images())
        self.add(55400, Upright(60, GRAY).images())  # the last known charge
        self.add(WAYS, ways())
        self.add(SMALLS, small())
        self.add(DRAINS, drains(190, 120, 50, 22))
        assert len(self.images) == 3 + 6 + 4*16 + 2*(WAY_LEVELS+1) + SMALL_LEVELS+1 + 4
        self.both(200, 55000, 0, 0)
        self.place(201, 55002, LEFT, 0)
        self.both(202, 55003, 146, 0)
        self.numbers(203, 55032, CHARGE, 656, 66)
        self.both(206, WAYS, *WAY_SPOT)
        self.numbers(207, 55064, READING, 286, 236, AMPS)
        self.numbers(213, 55064, READING, 616, 236)
        self.numbers(216, 55064, READING, 286, 306)
        self.both(219, DRAINS, 286 - 120, 306 - 50)
        self.readings()
        return self.save(target)
