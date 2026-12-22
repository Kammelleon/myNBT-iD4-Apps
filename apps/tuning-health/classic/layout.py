# SPDX-License-Identifier: GPL-3.0-only
# boost, rail pressure and lambda with their targets, then the three temperatures
from pathlib import Path

from classic_page import LEFT, MIDDLE, RIGHT, ClassicPage
from classic_slider import Slider

ROWS = ((61, 54), (131, 134), (201, 214))
CENTRES = ((140, 92), (460, 282), (780, 449))


class Panel(ClassicPage):
    def __init__(self):
        super().__init__(Path(__file__).resolve().parents[1] / "page/template.xml")

    def comparison(self, i, y, row):
        self.word(46 + i, (24, y), (16, row), LEFT, 154)
        self.word(49 + i, (310, y), (270, row), RIGHT, 100)
        if i < 2:
            self.word(52 + i, (320, y), (280, row), LEFT, 74, "grey")
        self.word(54 + i, (866, y), (506, row), RIGHT, 100)
        self.word(57 + i, (310, y), (270, row), RIGHT, 100, "orange")

    def temperature(self, i, x, column):
        self.word(62 + i, (x, 342), (column, 353), MIDDLE, 184)
        value, split = (x + 1, 291), (column + 1, 309)
        self.word(65 + i, value, split, RIGHT, 76)
        self.word(68 + i, (x + 9, 291), (column + 9, 309), LEFT, 56, "grey")
        self.word(71 + i, value, split, RIGHT, 76, "orange")

    def generate(self, target):
        bar = Slider(self, 55000, 330)
        for i, (y, row) in enumerate(ROWS):
            bar.place(31 + 2*i, (420, y), (16, row + 40))
            for j, x in enumerate((24, 295, 567)):
                split = (85, 278) if (i, j) == (2, 1) else None
                self.rule(37 + 3*i + j, (x, y + 36), split)
            self.comparison(i, y, row)
        self.word(60, (866, 17), (506, 17), RIGHT, 134, "grey")
        self.word(61, (740, 17), (348, 17), RIGHT, 92, "grey")
        for i, (x, column) in enumerate(CENTRES):
            self.temperature(i, x, column)
        return self.save(target)
