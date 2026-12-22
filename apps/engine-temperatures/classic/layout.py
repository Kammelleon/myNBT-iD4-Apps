# SPDX-License-Identifier: GPL-3.0-only
# temperature dials become rows beside the split screen
import math
from pathlib import Path

from classic_gauge import START, SWEEP
from classic_page import MIDDLE, ClassicPage

CENTRES = (155, 465, 775)
ROWS = (42, 114, 186, 258, 332)


class Panel(ClassicPage):
    def __init__(self):
        super().__init__(Path(__file__).resolve().parents[1] / "page/template.xml")

    def labels(self, i, x):
        y, row = 152, ROWS[i]
        for j, radius in enumerate((66, 68, 72, 68, 66)):
            angle = math.radians(START - SWEEP * j / 4)
            spot = x + round(radius * math.cos(angle)), y - round(radius * math.sin(angle))
            self.word(59 + 5*i + j, spot, None, MIDDLE, 82, "grey")
        self.word(74 + i, (x, y), (362, row), MIDDLE, 90)
        self.word(77 + i, (x, y + 60), (430, row), MIDDLE, 66, "grey")
        self.word(80 + i, (x, 289), (124, row), MIDDLE, 216)
        self.word(87 + i, (x, y), (362, row), MIDDLE, 90, "orange")

    def generate(self, target):
        self.add_gauge(55000, 1)
        for i, x in enumerate(CENTRES):
            self.gauge(31 + i, 34 + 8*i, [(x, 152)])
            self.labels(i, x)
        self.rule(58, (288, 317), (90, 291))
        self.word(83, (155, 361), (124, ROWS[3]), MIDDLE, 216)
        self.word(84, (324, 361), (390, ROWS[3]), MIDDLE, 148)
        self.word(85, (590, 361), (124, ROWS[4]), MIDDLE, 180)
        self.word(86, (775, 361), (390, ROWS[4]), MIDDLE, 220)
        self.word(90, (324, 361), (390, ROWS[3]), MIDDLE, 148, "orange")
        return self.save(target)
