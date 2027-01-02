# SPDX-License-Identifier: GPL-3.0-only
# a list as in the head unit's own menus with the filter beside it, which leaves the page beside the split screen
from pathlib import Path

from classic_page import LEFT, RIGHT, ClassicPage
from cutaway import COOL, HOT, SLICES, STEPS, Cutaway
import request_button

ART = Path(__file__).resolve().parents[1] / "art"
PICTURE, SPOT = 400, (570, 116)  # the width and the place of the filter
ROWS = 5
NAMES, VALUES, UNITS, TIMES = 120, 460, 470, 484
NAME, VALUE, UNIT, FIRE = 43, 48, 53, 58  # the first word of each kind, the last a value in orange
STATE = 59  # what the regeneration does in white, orange and grey, the first two with a time


def line(row):
    return 18 + 50 * row


class Panel(ClassicPage):
    def __init__(self):
        super().__init__(Path(__file__).resolve().parents[1] / "page/template.xml")

    # the list keeps its place beside the split screen
    def cell(self, model, x, y, align, width, colour="white"):
        self.word(model, (x, y), (x, y), align, width, colour)

    def generate(self, target):
        cutaway = Cutaway(ART / "filter.png", ART / "glow.png", PICTURE)
        self.add(55000, [cutaway.picture])
        self.add(55001, cutaway.states(COOL))
        self.add(55037, cutaway.states(HOT))
        self.place(31, 55000, *SPOT)
        for i in range(SLICES):
            left, top, _, _ = cutaway.box(i)
            self.place(32 + i, 55001 + (STEPS + 2) * i, SPOT[0] + left, SPOT[1] + top)
        for row in range(ROWS):
            y = line(row)
            self.rule(38 + row, *((NAMES, y + 24),) * 2)
            self.cell(NAME + row, NAMES, y, LEFT, 250)
            self.cell(VALUE + row, VALUES, y, RIGHT, 120)
            self.unit(UNIT + row, (UNITS, y), (UNITS, y), 80)
        self.cell(FIRE, VALUES, line(1), RIGHT, 120, "orange")
        for model, colour in ((STATE, "white"), (STATE + 2, "orange"), (STATE + 4, "grey")):
            self.cell(model, NAMES, 262, LEFT, 400 if colour == "grey" else 250, colour)
            if colour != "grey":
                self.cell(model + 1, TIMES, 262, RIGHT, 130, colour)
        return self.save(target)

    def widgets(self):
        super().widgets()
        request_button.add_row(self)
