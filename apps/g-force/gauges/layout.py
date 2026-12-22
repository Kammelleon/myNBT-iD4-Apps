# SPDX-License-Identifier: GPL-3.0-only
# image ids and positions for the full and split layouts
from pathlib import Path

from art import RING, backdrop, controls, decimals, labels
from ring import dots
from slanted import MARGIN, RED, cell, numerals
from sport_panel import Panel as SportPanel


class Panel(SportPanel):
    def __init__(self):
        super().__init__(Path(__file__).resolve().parents[1] / "page/template.xml")

    def generate(self, target):
        self.add(55000, [backdrop(False), backdrop(True)])
        self.add(55002, RING.states())
        self.add(55164, dots())
        self.add(55606, decimals(84))
        self.add(55622, decimals(28))
        self.add(55638, decimals(28, RED))
        self.add(55654, numerals(56))
        self.add(55666, controls(False))
        self.add(55697, controls(True))
        self.add(55728, labels())
        self.place(200, 55000, 0, 0)
        self.move([200], 0, 0)
        self.place(201, 55001, 700, 0)
        for sector in range(6):
            x, y = RING.bounds(sector)[:2]
            self.place(202+sector, 55002+sector*27, x+2, y+18)
        model = 208
        for y in range(-2, 3):
            for x in range(-2, 3):
                if abs(x)+abs(y) < 4:
                    self.place(model, 55164, 126+63*x, 142+63*y)
                    model += 1
        self.readings()
        self.move(range(202, 247), 0, 0)
        return self.save(target)

    def readings(self):
        for i in range(6):
            base, size = (55606, 84) if i < 2 else (55622, 28)
            x, y = (372, 144+120*i) if i < 2 else (390+80*(i-2), 356)
            for j, offset in enumerate((0, 1.5, 2.5)):
                left = x + round(offset*cell(size)) - MARGIN
                self.place(229+3*i+j, base+(15, 10, 11)[j], left, y-self.images[base].height+4)
        for i in range(6):
            self.place(247+i, 55665 if i % 3 else 55664, 960-(1+i%3)*cell(56), 48+110*(i//3))
        self.place(253, 55666, 756, 108)
        self.place(254, 55712, 756, 218)
        self.place(255, 55728, 874, 261)
        self.place(256, 55731, 986, 177)
