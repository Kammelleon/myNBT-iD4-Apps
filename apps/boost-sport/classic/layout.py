# SPDX-License-Identifier: GPL-3.0-only
# engine speed and torque on two gauges, speed and temperatures in rows; the words are in classic.hpp's order
from pathlib import Path

from classic_page import LEFT, MIDDLE, RIGHT, ClassicPage

SCALE = .95  # the largest pair of gauges that fits beside the split screen
# the middle of each gauge, in full and beside the split screen
GAUGES = ((145, 185), (144, 146)), ((450, 185), (400, 146))
# the rows: their middle lines, and where names start, values end and units start
ROWS, NAME, VALUE, UNIT = (107, 173, 239), 632, 846, 856
# beside the split screen: where the values of each column end and its name starts, and the lines of both
COLUMNS, VALUES, NAMES = ((78, 42), (262, 206), (418, 396)), 318, 356


class Panel(ClassicPage):
    def __init__(self):
        super().__init__(Path(__file__).resolve().parents[1] / "page/template.xml")

    def generate(self, target):
        self.add_gauge(55000, SCALE)
        for i, spots in enumerate(GAUGES):
            self.gauge(31 + i, 33 + 8 * i, spots)
        self.rule(49, (NAME, 136), (18, 286))
        self.rule(50, (NAME, 202), None)
        for i, spots in enumerate(GAUGES):
            self.readings(51 + 5 * i, 61 + i, 63 + i, spots)
            self.word(65 + i, *((x, y + below) for (x, y), below in zip(spots, (158, 118))), MIDDLE, 260)
        for i, (y, (value, name)) in enumerate(zip(ROWS, COLUMNS)):
            self.word(67 + i, (NAME, y), (name, NAMES), LEFT, 200)
            self.word(70 + i, (VALUE, y), (value, VALUES), RIGHT, 76)
            self.word(73 + i, (UNIT, y), (value + 10, VALUES), LEFT, 110, colour="grey")
        # a temperature that is too high, in the place of the white one
        for i in (1, 2):
            self.word(75 + i, (VALUE, ROWS[i]), (COLUMNS[i][0], VALUES), RIGHT, 76, colour="orange")
        return self.save(target)
