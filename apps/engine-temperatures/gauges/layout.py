# SPDX-License-Identifier: GPL-3.0-only
# the temperature dials, charge air band and engine state
from pathlib import Path

from art import AIR, RING, STATES, backdrop, symbol
from draw import WHITE
from slanted import LIGHT, MARGIN, RED, cell, numerals
from sport_panel import Panel as SportPanel


class Panel(SportPanel):
    def __init__(self):
        super().__init__(Path(__file__).resolve().parents[1] / "page/template.xml")

    def sectors(self, model, base, shape, x, y):
        for i in range(shape.sectors):
            left, top, _, _ = shape.box(i)
            self.place(model+i, base+i*STATES, x+left, y+top)

    def digits(self, model, base, size, right, baseline):
        for i in range(3):
            left = right - cell(size)*(i+1) - MARGIN
            self.place(model+i, base+(11 if i else 10), left, baseline-self.images[base].height+4)

    def dials(self, pitch):
        for i in range(3):
            self.sectors(202+6*i, 55004, RING, i*pitch, 64)
            for row, count in enumerate((3, 2)):
                for j in range(count):
                    left = round(115 + i*pitch + (j-count/2)*cell(60)) - MARGIN
                    glyph = 55094 if not row and j == 1 else 55095
                    self.place(220+5*i+3*row+j, glyph, left, 200-self.images[55084].height)

    def generate(self, target):
        for base, width, pitch in ((55000, 1024, 240), (55002, 690, 230)):
            self.add(base, (backdrop(width, pitch, unit) for unit in ("°C", "°F")))
        self.add(55004, RING.states())
        self.add(55052, AIR.states())
        for base, size in ((55084, 60), (55120, 76), (55144, 38)):
            self.add(base, numerals(size))
            self.add(base+12, numerals(size, RED))
        self.add(55108, numerals(60, LIGHT))
        self.add(55168, (symbol(t, 232, 52, RED if t == "TOO HOT" else WHITE)
                         for t in ("−", "WARMING", "READY", "TOO HOT")))
        self.place(200, 55000, 0, 0)
        self.split = True
        self.place(201, 55002, 0, 0)
        self.dials(230)
        self.digits(242, 55144, 38, 210, 354)
        self.place(245, 55168, 440, 306)
        self.split = False
        self.dials(240)
        self.sectors(235, 55052, AIR, 756, 162)
        self.digits(239, 55120, 76, 930, 140)
        self.place(245, 55168, 762, 270)
        return self.save(target)
