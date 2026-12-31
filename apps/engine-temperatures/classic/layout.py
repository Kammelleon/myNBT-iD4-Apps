# SPDX-License-Identifier: GPL-3.0-only
# temperature dials become rows beside the split screen
import math
from pathlib import Path

from classic_gauge import START, SWEEP
from classic_page import LEFT, MIDDLE, ClassicPage

CENTRES = (155, 465, 775)
ROWS = (42, 114, 186, 258, 332)
NAME = 48  # where the names of the rows start
WIDTHS = 131, 170, 142, 174, 117  # of the names in iDrive's font, to centre them under a gauge


class Panel(ClassicPage):
    def __init__(self, manual=False):
        super().__init__(Path(__file__).resolve().parents[1] / "page/template.xml")
        self.manual = manual

    # without the line the automatic page has one image model less, so its words start one earlier
    def word(self, model, *args, **kwargs):
        super().word(model - (not self.manual), *args, **kwargs)

    # name: which of the widths, when it is not that of the row
    def name(self, model, row, full, name=None):
        width = WIDTHS[row if name is None else name]
        self.word(model, (full[0] - width // 2, full[1]), (NAME, ROWS[row]), LEFT, 200)

    def labels(self, i, x):
        y, row = 152, ROWS[i]
        for j, radius in enumerate((66, 68, 72, 68, 66)):
            angle = math.radians(START - SWEEP * j / 4)
            spot = x + round(radius * math.cos(angle)), y - round(radius * math.sin(angle))
            self.word(59 + 5*i + j, spot, None, MIDDLE, 82, "grey")
        self.word(74 + i, (x, y), (362, row), MIDDLE, 90)
        self.word(77 + i, (x, y + 60), (430, row), MIDDLE, 66, "grey")
        self.name(80 + i, i, (x, 289), 3 if self.manual and i == 2 else i)
        self.word((85 if self.manual else 87) + i, (x, y), (362, row), MIDDLE, 90, "orange")

    # only in full: beside the split screen the five rows leave no room
    def fan(self, model, x):
        self.word(model, (x, 361), None, MIDDLE, 210)

    def below(self):
        self.name(83, 3, (92, 361))
        self.word(84, (232, 361), (390, ROWS[3]), MIDDLE, 140)
        self.name(85, 4, (424, 361))
        self.word(86, (588, 361), (390, ROWS[4]), MIDDLE, 140)
        self.word(90, (232, 361), (390, ROWS[3]), MIDDLE, 140, "orange")
        self.fan(91, 790)

    # a manual car has charge air on the third gauge, and only the engine and the fan follow
    def engine(self):
        self.word(83, (230, 361), (NAME, ROWS[3]), LEFT, 140)
        self.word(84, (440, 361), (390, ROWS[3]), MIDDLE, 160)
        self.fan(88, 720)

    def generate(self, target):
        self.add_gauge(55500 if self.manual else 55000, 1)
        for i, x in enumerate(CENTRES):
            self.gauge(31 + i, 34 + 8*i, [(x, 152)])
            self.labels(i, x)
        # the automatic page is at iDrive's limit of 60 with the fan, so only the manual one keeps the line
        if self.manual:
            self.rule(58, (288, 317), (48, 291))
            self.engine()
        else:
            self.below()
        return self.save(target)
