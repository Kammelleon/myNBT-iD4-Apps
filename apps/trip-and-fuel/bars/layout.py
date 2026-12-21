# SPDX-License-Identifier: GPL-3.0-only
# the images and model positions of both Trip and Fuel layouts
from pathlib import Path

from art import LEVEL, NOW, RANGE, RATE, SIDE, TANK, TRIP
from art import average_marks, backdrop, fraction_width, fractions, labels, rates, reserve, side, tank
from dial import BLADES
from draw import WHITE
from slanted import LIGHT, MARGIN, RED, cell, numerals
from sport_panel import Panel as SportPanel
from split_screen import WIDTH


class Panel(SportPanel):
    def __init__(self):
        super().__init__(Path(__file__).resolve().parents[1] / "page/template.xml")

    def assets(self):
        self.add(55000, [backdrop(), side("°C"), side("°F")])
        self.add(55010, TANK.states())
        self.add(55060, RATE.states())
        self.add(55130, numerals(RANGE))
        self.add(55142, labels(("KM", "MI"), range(0, 4*cell(RANGE), cell(RANGE)), 28))
        self.add(55150, numerals(LEVEL))
        self.add(55162, tank())
        self.add(55165, reserve())
        self.add(55170, numerals(NOW))
        self.add(55182, fractions(NOW))
        self.add(55193, rates())
        self.add(55200, numerals(TRIP))
        self.add(55212, fractions(TRIP, places=2))
        step, part = cell(TRIP), fraction_width(TRIP)
        self.add(55233, labels(("L/100 KM", "MPG", "KM/L"), (0, part, step+part)))
        self.add(55242, labels(("KM/H", "MPH"), range(0, 3*step, step)))
        self.add(55248, labels(("KM", "MI"), range(0, 6*step, step)))
        for base, color in ((55260, WHITE), (55283, LIGHT)):
            self.add(base, numerals(SIDE, color))
            self.add(base+12, fractions(SIDE, color))
        self.add(55306, average_marks())
        self.add(55356, numerals(LEVEL, RED))

    def glyph(self, model, image, x, baseline):
        self.place(model, image, x-MARGIN, baseline-self.images[image].height+4)

    def left(self, model, base, size, count, x, baseline, unit):
        for i in range(count):
            self.glyph(model+i, base+(11 if i else 10), x+i*cell(size), baseline)
        self.place(model+count, unit, x+cell(size), baseline-28)

    def right(self, model, base, size, count, x, baseline, decimal=False):
        if decimal:
            x -= fraction_width(size)
            self.glyph(model+count, base+22, x, baseline)
        for i in range(count):
            self.glyph(model+i, base+(11 if i else 10), x-(i+1)*cell(size), baseline)

    def bar(self, model, base, band, x, y):
        for sector in range(band.sectors):
            self.place(model+sector, base+sector*(BLADES+2), x+band.box(sector)[0], y)

    def generate(self, target):
        self.assets()
        self.place(31, 55000, 0, 0)
        self.place(32, 55001, WIDTH, 0)
        self.left(33, 55130, RANGE, 4, 8, 116, 55142)
        self.right(38, 55150, LEVEL, 2, 672, 34)
        self.place(40, 55162, 292, 0)
        self.place(41, 55165, 490, 2)
        self.bar(42, 55010, TANK, 292, 60)
        self.right(48, 55170, NOW, 3, 572, 200, True)
        self.place(52, 55197, 4, 176)
        self.bar(53, 55060, RATE, 4, 216)
        self.left(61, 55200, TRIP, 2, 8, 352, 55233)
        self.glyph(64, 55232, 8+cell(TRIP), 352)
        self.left(65, 55200, TRIP, 3, 240, 352, 55242)
        self.left(69, 55200, TRIP, 6, 472, 352, 55248)
        self.right(76, 55260, SIDE, 3, 960, 86, True)
        self.right(80, 55260, SIDE, 3, 960, 198)
        self.right(83, 55260, SIDE, 3, 960, 310, True)
        self.place(87, 55306, 4, 243)
        self.move([31, *range(33, 76)], 0, 0)
        return self.save(target)
