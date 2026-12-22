# SPDX-License-Identifier: GPL-3.0-only
# engine speed and torque on two gauges, speed and temperatures in rows; the words are in classic.hpp's order
import math
from pathlib import Path

from classic_gauge import CENTER, SECTORS, START, STEPS, SWEEP, Gauge
from classic_page import LEFT, MIDDLE, RIGHT, ClassicPage

SCALE = .95  # the largest pair of gauges that fits beside the split screen
STATES = STEPS + 2
# the middle of each gauge, in full and beside the split screen
GAUGES = ((145, 185), (144, 146)), ((450, 185), (400, 146))
# the rows: their middle lines, and where names start, values end and units start
ROWS, NAME, VALUE, UNIT = (107, 173, 239), 632, 846, 856
# beside the split screen: where the values of each column end and its name starts, and the lines of both
COLUMNS, VALUES, NAMES = ((78, 42), (262, 206), (418, 396)), 318, 356


class Panel(ClassicPage):
    def __init__(self):
        super().__init__(Path(__file__).resolve().parents[1] / "page/template.xml")

    def gauge(self, model, sectors, spots):
        for self.split, (x, y) in enumerate(spots):
            left, top = (round(at - CENTER * SCALE) for at in (x, y))
            self.place(model, 55000, left, top)
            for sector in range(SECTORS):
                dx, dy, _, _ = self.shape.box(sector)
                self.place(sectors + sector, 55001 + sector * STATES, left + dx, top + dy)
        self.split = False

    # five numbers along the scale, the reading in the middle, its unit and its name
    def readings(self, numbers, value, unit, name, spots):
        for i in range(5):
            angle, radius = math.radians(START - SWEEP * i / 4), (63, 69, 72, 69, 63)[i]
            self.word(numbers + i, *((x + round(radius * math.cos(angle)), y - round(radius * math.sin(angle)))
                                     for x, y in spots), MIDDLE, 90, colour="grey")
        self.word(value, *spots, MIDDLE, 120)
        self.word(unit, *((x, y + 60) for x, y in spots), MIDDLE, 100, colour="grey")
        self.word(name, *((x, y + below) for (x, y), below in zip(spots, (158, 118))), MIDDLE, 260)

    def generate(self, target):
        self.shape = Gauge(SCALE)
        self.add(55000, [self.shape.scale()])
        self.add(55001, [*self.shape.states(), self.shape.resting()])
        for i, spots in enumerate(GAUGES):
            self.gauge(31 + i, 33 + 8 * i, spots)
        self.rule(49, (NAME, 136), (18, 286))
        self.rule(50, (NAME, 202), None)
        for i, spots in enumerate(GAUGES):
            self.readings(51 + 5 * i, 61 + i, 63 + i, 65 + i, spots)
        for i, (y, (value, name)) in enumerate(zip(ROWS, COLUMNS)):
            self.word(67 + i, (NAME, y), (name, NAMES), LEFT, 200)
            self.word(70 + i, (VALUE, y), (value, VALUES), RIGHT, 76)
            self.word(73 + i, (UNIT, y), (value + 10, VALUES), LEFT, 110, colour="grey")
        # a temperature that is too high, in the place of the white one
        for i in (1, 2):
            self.word(75 + i, (VALUE, ROWS[i]), (COLUMNS[i][0], VALUES), RIGHT, 76, colour="orange")
        return self.save(target)
