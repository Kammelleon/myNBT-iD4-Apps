# SPDX-License-Identifier: GPL-3.0-only
# Trip and Fuel image database and Classic component positions
from pathlib import Path

from PIL import Image

from draw import WHITE
from slanted import LIGHT, MARGIN, RED, cell, flat, numerals, write
from sport_panel import Panel as SportPanel
from unit_labels import DIAL, TANK, backdrop, climate, fuel_labels, markers, range_units, reserve, scales


def decimals(size, color=WHITE):
    width = cell(size)
    for glyph in numerals(size, color):
        image = Image.new("RGBA", (width*3//2+2*MARGIN, glyph.height))
        image.paste(glyph)
        yield image
    for i in range(10):
        image = Image.new("RGBA", image.size)
        write(image, "."+str(i), MARGIN-size*.04, image.height-4, size, color, "Bold")
        yield flat(image, 24)


class Panel(SportPanel):
    def __init__(self):
        super().__init__(Path(__file__).resolve().parents[1] / "page/template.xml")

    def generate(self, target):
        self.add(55000, (backdrop(miles) for miles in (False, True)))
        self.add(55002, (climate(unit) for unit in ("°C", "°F")))
        self.add(55004, DIAL.states())
        self.add(55068, TANK.states())
        self.add(55116, scales())
        self.add(55123, markers())
        self.add(55173, fuel_labels())
        self.add(55177, reserve())
        self.add(55179, decimals(78))
        self.add(55201, numerals(112))
        self.add(55213, range_units())
        self.add(55221, numerals(30))
        self.add(55233, decimals(40))
        self.add(55255, decimals(56))
        self.add(55277, decimals(56, LIGHT))
        self.add(55299, numerals(30, RED))
        self.place(31, 55000, 0, 0)
        self.place(32, 55002, 700, 0)
        for dial, model, base, x, y in ((DIAL, 33, 55004, 2, 26), (TANK, 41, 55068, 352, 176)):
            for i in range(dial.sectors):
                left, top = dial.box(i)[:2]
                self.place(model+i, base+8*i, x+left, y+top)
        self.place(47, 55120, 2, 26)
        self.place(48, 55123, 2, 26)
        self.place(49, 55173, 352, 206)
        self.place(50, 55177, 530, 206)
        self.readings()
        self.move([31, *range(33, 77)], 0, 0)
        return self.save(target)

    def cells(self, model, base, count, size, x, y, right=False):
        for i in range(count):
            left = x + (-1-i if right else i)*cell(size) - MARGIN
            self.place(model+i, base+(11 if i else 10), left, y-self.images[base].height+4)

    def readings(self):
        for row in (0, 1):
            for i in range(4-row):
                left = round(162 + (i-(4-row)/2-.2)*cell(78)) - MARGIN
                model = 51+4*row+i
                self.place(model, 55189 if model == 56 else 55190, left, 212-self.images[55179].height)
        self.cells(58, 55201, 4, 112, 356, 150)
        self.place(62, 55213, 356, 124)
        self.cells(63, 55221, 2, 30, 672, 226, True)
        self.cells(65, 55233, 3, 40, 356, 326)
        self.cells(68, 55233, 3, 40, 466, 326)
        self.cells(71, 55233, 6, 40, 552, 326)
        for model, y in ((77, 96), (84, 296)):
            self.cells(model, 55255, 3, 56, 928, y, True)
            self.place(model+3, 55266, 928-MARGIN, y-self.images[55255].height+4)
        self.cells(81, 55255, 3, 56, 966, 196, True)
