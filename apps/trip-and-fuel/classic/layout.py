# SPDX-License-Identifier: GPL-3.0-only
# consumption and fuel on two gauges, range, average and trip in rows; the words are in classic.hpp's order
from pathlib import Path

from classic_page import LEFT, MIDDLE, RIGHT, ClassicPage

# the middle of each gauge, in full and beside the split screen
GAUGES = ((145, 185), (144, 146)), ((450, 185), (400, 146))
# the rows: their middle lines, and where names start, values end and units start
ROWS, NAME, VALUE, UNIT = (107, 173, 239), 632, 882, 892
# beside the split screen: where the values of each column end and its name starts, and the lines of both
COLUMNS, VALUES, NAMES = ((84, 28), (240, 180), (465, 404)), 318, 356


class Panel(ClassicPage):
    def __init__(self):
        super().__init__(Path(__file__).resolve().parents[1] / "page/template.xml")

    def generate(self, target):
        self.add_gauge(55000, .95)
        for i, spots in enumerate(GAUGES):
            self.gauge(31 + i, 33 + 8 * i, spots)
        self.rule(49, (NAME, 136), (18, 286))
        self.rule(50, (NAME, 202), None)
        for i, spots in enumerate(GAUGES):
            self.readings(51 + 5 * i, 61 + i, 63 + i, spots, below=72, width=150)
            self.word(65 + i, *((x, y + below) for (x, y), below in zip(spots, (158, 118))), MIDDLE, 260)
        for i, (y, (value, name)) in enumerate(zip(ROWS, COLUMNS)):
            self.word(67 + i, (NAME, y), (name, NAMES), LEFT, 150)
            self.word(70 + i, (VALUE, y), (value, VALUES), RIGHT, (84, 78, 124)[i])
            self.word(73 + i, (UNIT, y), (value + 10, VALUES), LEFT, 90, colour="grey")
        # little fuel left, in the place of the white number
        self.word(76, *GAUGES[1], MIDDLE, 120, colour="orange")
        return self.save(target)
