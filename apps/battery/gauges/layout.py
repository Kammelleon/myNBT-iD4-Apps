# SPDX-License-Identifier: GPL-3.0-only
# the dial with the charge in it and two large readings; beside the split screen without the column on the right
from pathlib import Path

from art import CENTER, DIAL, at_center, backdrop
from column import LEFT, add_column, backdrop as right_backdrop
from numbers_row import SIZE, Glyphs, row
from draw import GRAY
from sport_panel import Panel as SportPanel
from words import FIRE, slanted

STATES = 8  # of a sector of the dial
CHARGE, AMPS, HEAT, WIDE = Glyphs(76), Glyphs(74), Glyphs(54), Glyphs(46)
AMP_CELLS = "0.0000"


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

    def generate(self, target):
        self.add(55000, map(backdrop, (False, True)))
        self.add(55002, [right_backdrop()])
        self.add(55003, slanted(296, 32, 19))
        self.add(55032, WIDE.images())
        for i, glyphs in enumerate((CHARGE, Glyphs(76, FIRE), AMPS, HEAT)):
            self.add(55250 + SIZE * i, glyphs.images())
        self.add(55170, DIAL.states())
        self.add(55400, Glyphs(76, GRAY).images())  # the last known charge
        self.both(200, 55000, 0, 0)
        self.place(201, 55002, LEFT, 0)
        left, top = at_center(DIAL.size)
        for i in range(DIAL.sectors):
            x, y, _, _ = DIAL.box(i)
            self.both(209 + i, 55170 + STATES * i, left + x, top + y)
        self.both(202, 55003, 388, 32)
        self.numbers(203, 55282, AMPS, 644, 190, AMP_CELLS)
        self.numbers(217, 55250, CHARGE, CENTER[0] + 3 * CHARGE.cell // 2 + 2, 230)
        self.numbers(220, 55298, HEAT, 620, 326)
        add_column(self, 223, 55032, WIDE)
        return self.save(target)
