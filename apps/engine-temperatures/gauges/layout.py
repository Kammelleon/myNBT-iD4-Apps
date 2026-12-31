# SPDX-License-Identifier: GPL-3.0-only
# the temperature dials, charge air band and engine state
from pathlib import Path

from art import AIR, RING, STATES, backdrop, fan_label, symbol
from PIL import Image

from draw import WHITE
from slanted import LIGHT, MARGIN, RED, cell, numerals
from sport_panel import Panel as SportPanel


class Panel(SportPanel):
    def __init__(self, manual=False):
        super().__init__(Path(__file__).resolve().parents[1] / "page/template.xml")
        self.manual = manual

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

    def fan(self, model, baseline):
        self.add(55172, [fan_label(), Image.new("RGBA", (252, 30))])
        self.place(model+3, 55172, 756, baseline-22)
        self.digits(model, 55144, 38, 975, baseline)

    # a manual car has charge air on the third dial, and the engine alone beside or below the dials
    def generate(self, target):
        first = 55500 if self.manual else 55000
        for base, width, pitch in ((first, 1024, 240), (first+2, 690, 230)):
            self.add(base, (backdrop(width, pitch, unit, self.manual) for unit in ("°C", "°F")))
        self.add(55004, RING.states())
        if not self.manual:
            self.add(55052, AIR.states())
        for base, size in ((55084, 60), (55144, 38)) if self.manual else ((55084, 60), (55120, 76), (55144, 38)):
            self.add(base, numerals(size))
            self.add(base+12, numerals(size, RED))
        self.add(55108, numerals(60, LIGHT))
        self.add(55168, (symbol(t, 232, 52, RED if t == "TOO HOT" else WHITE)
                         for t in ("−", "WARMING", "READY", "TOO HOT")))
        self.place(200, first, 0, 0)
        self.split = True
        self.place(201, first+2, 0, 0)
        self.dials(230)
        if not self.manual:
            self.digits(242, 55144, 38, 210, 354)
        engine = 235 if self.manual else 245
        self.place(engine, 55168, 314 if self.manual else 440, 306)
        self.split = False
        self.dials(240)
        if not self.manual:
            self.sectors(235, 55052, AIR, 756, 162)
            self.digits(239, 55120, 76, 930, 140)
        self.place(engine, 55168, 762, 172 if self.manual else 270)
        self.fan(engine + 1, 290 if self.manual else 228)
        return self.save(target)
