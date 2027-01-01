# SPDX-License-Identifier: GPL-3.0-only
# the comparisons with their targets, then a line each for the temperatures, the oil pressure and the performance
# values; beside the split screen the names stand under their values
from pathlib import Path

from classic_page import LEFT, RIGHT, ClassicPage
from classic_slider import Slider

HEADING = 17
ROWS = (60, 55), (108, 95), (156, 135)
# the left end of each name and the right end of its value, in the lines of the full page
HEAT, HEAT_LINE = ((24, 262), (350, 482), (650, 850)), 218
OIL, OIL_LINE = ((24, 294), (430, 612), (680, 880)), 268
SPEED, SPEED_LINE = (104, 430, 730), 318
COLUMNS = 16, 246, 476  # beside the split screen
HEAT_LINES, OIL_LINES, SPLIT_SPEED_LINE = (179, 213), (258, 292), 342  # there the values, then the names under them
FIRST_WORD = 46


class Panel(ClassicPage):
    def __init__(self):
        super().__init__(Path(__file__).resolve().parents[1] / "page/template.xml")

    def comparison(self, i, y, row):
        self.word(FIRST_WORD + i, (24, y), (16, row), LEFT, 130)
        self.word(FIRST_WORD + 3 + i, (310, y), (236, row), RIGHT, 90)
        if i < 2:
            self.unit(FIRST_WORD + 6 + i, (320, y), (246, row), 60)
        self.word(FIRST_WORD + 8 + i, (866, y), (680, row), RIGHT, 90)
        self.word(FIRST_WORD + 11 + i, (310, y), (236, row), RIGHT, 90, "orange")

    # three names, each with its value
    def readings(self, names, values, places, line, lines):
        for i, ((left, right), column) in enumerate(zip(places, COLUMNS)):
            self.word(names + i, (left, line), (column, lines[1]), LEFT, 200)
            self.word(values + i, (right, line), (column + 76, lines[0]), RIGHT, 76)

    def generate(self, target):
        bar = Slider(self, 55000, 250)
        for i, (y, row) in enumerate(ROWS):
            bar.place(31 + 2 * i, (450, y), (330, row))
            for j, x in enumerate((24, 295, 567)):
                self.rule(37 + 3 * i + j, (x, y + 20), None)
            self.comparison(i, y, row)
        self.word(FIRST_WORD + 14, (866, HEADING), (680, HEADING), RIGHT, 134, "grey")
        self.readings(FIRST_WORD + 15, FIRST_WORD + 18, HEAT, HEAT_LINE, HEAT_LINES)
        for i, ((_, right), column) in enumerate(zip(HEAT, COLUMNS)):
            value, split = (right, HEAT_LINE), (column + 76, HEAT_LINES[0])
            self.unit(FIRST_WORD + 21 + i, (right + 8, HEAT_LINE), (column + 84, HEAT_LINES[0]), 56)
            self.word(FIRST_WORD + 24 + i, value, split, RIGHT, 76, "orange")
        self.readings(FIRST_WORD + 27, FIRST_WORD + 30, OIL, OIL_LINE, OIL_LINES)
        self.unit(FIRST_WORD + 33, (OIL[0][1] + 8, OIL_LINE), (COLUMNS[0] + 84, OIL_LINES[0]), 60)
        for i, (right, column) in enumerate(zip(SPEED, COLUMNS)):
            self.word(FIRST_WORD + 34 + i, (right, SPEED_LINE), (column + 84, SPLIT_SPEED_LINE), RIGHT, 90)
            self.unit(FIRST_WORD + 37 + i, (right + 8, SPEED_LINE), (column + 92, SPLIT_SPEED_LINE), 100)
        return self.save(target)
