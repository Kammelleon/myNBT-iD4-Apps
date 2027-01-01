# SPDX-License-Identifier: GPL-3.0-only
# the battery with each reading where it belongs; beside the split screen without the column on its right
from pathlib import Path

from art import backdrop
from column import LEFT, add_column, backdrop as right_backdrop
from cutaway import COOL, HOT, SLICES, STEPS, Cutaway
from numbers_row import Glyphs, row
from draw import GRAY
from sport_panel import Panel as SportPanel
from words import FIRE, ampere, slanted

ART = Path(__file__).resolve().parents[1] / "art"
WIDE, CHARGE, SMALL = Glyphs(46), Glyphs(60), Glyphs(27)
WIDTH, SPOT = 470, (40, 46)  # of the battery
AMPS = "0.0000"


class Panel(SportPanel):
    def __init__(self):
        super().__init__(Path(__file__).resolve().parents[1] / "page/template.xml")

    # beside the split screen everything keeps its place
    def both(self, model, image, x, y):
        self.place(model, image, x, y)
        self.move([model], 0, 0)

    def numbers(self, model, base, glyphs, right, baseline, kinds="000", **first):
        after = row(self, model, base, glyphs, right, baseline, kinds, **first)
        self.move(range(model, after), 0, 0)

    def generate(self, target):
        cutaway = Cutaway(ART / "battery.png", ART / "glow.png", WIDTH)
        self.add(55000, map(backdrop, (False, True)))
        self.add(55002, [right_backdrop()])
        self.add(55003, slanted(330, 27, 21))
        self.add(55010, ampere(19))
        self.add(55016, SMALL.images())
        self.add(55032, WIDE.images())
        self.add(55048, CHARGE.images())
        self.add(55170, [cutaway.picture])
        self.add(55180, Glyphs(60, FIRE).images())
        self.add(55200, cutaway.states(COOL))
        self.add(55236, cutaway.states(HOT))
        self.both(210, 55170, *SPOT)
        for i in range(SLICES):
            left, top, _, _ = cutaway.box(i)
            self.both(211 + i, 55200 + (STEPS + 2) * i, SPOT[0] + left, SPOT[1] + top)
        self.add(55400, Glyphs(60, GRAY).images())  # the last known charge
        self.both(200, 55000, 0, 0)
        self.place(201, 55002, LEFT, 0)
        self.both(202, 55003, 116, 0)
        self.numbers(203, 55016, SMALL, 340, 27, AMPS, first=11)
        self.both(209, 55010, 344, 9)
        self.numbers(217, 55048, CHARGE, 656, 124)
        self.numbers(220, 55032, WIDE, 530, 360)
        add_column(self, 223, 55032, WIDE)
        return self.save(target)
