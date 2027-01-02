# SPDX-License-Identifier: GPL-3.0-only
# one gauge and four rows; beside the split screen the gauge over three columns
from pathlib import Path

from classic_gauge import CENTER, SECTORS
from classic_page import LEFT, MIDDLE, RIGHT, ClassicPage

GAUGE = (180, 185), (262, 152)
ROWS, NAME, VALUE, UNIT = (78, 142, 206, 270), 400, 850, 860
TARGETS, TARGET_ROW = 55066, 334
# beside the split screen: where the values of the columns end and their names start, and the lines of both
COLUMNS, VALUES, NAMES = ((92, 16), (262, 190), (430, 340)), 322, 358


class Panel(ClassicPage):
    def __init__(self):
        super().__init__(Path(__file__).resolve().parents[1] / "page/template.xml")

    # the target's red segment lies over the lit ones of the gauge
    def targets(self):
        self.add(TARGETS, self.shape.targets())
        for self.split, (x, y) in enumerate(GAUGE):
            for sector in range(SECTORS):
                dx, dy, _, _ = self.shape.box(sector)
                self.place(44 + sector, TARGETS + 3 * sector, x - CENTER + dx, y - CENTER + dy)
        self.split = False

    def generate(self, target):
        self.add_gauge(55000, 1)
        self.gauge(31, 32, GAUGE)
        for i, y in enumerate(ROWS):
            self.rule(40 + i, (NAME, y + 28), (16, 286) if not i else None)
        self.targets()
        self.readings(52, 57, 58, GAUGE)
        for i, y in enumerate(ROWS):
            value, name = COLUMNS[i] if i < 3 else (None, None)
            self.word(59 + i, (NAME, y), name and (name, NAMES), LEFT, 330)
            self.word(63 + i, (VALUE, y), value and (value, VALUES), RIGHT, 88)
            self.unit(67 + i, (UNIT, y), value and (value + 10, VALUES), 74)
        self.word(71, (GAUGE[0][0], 340), None, MIDDLE, 320)
        self.word(72, (NAME, TARGET_ROW), None, LEFT, 330, "orange")
        self.word(73, (VALUE, TARGET_ROW), None, RIGHT, 88)
        self.unit(74, (UNIT, TARGET_ROW), None, 74)
        return self.save(target)
