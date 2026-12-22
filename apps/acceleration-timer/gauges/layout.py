# SPDX-License-Identifier: GPL-3.0-only
# image ids and positions for the full and split layouts
from pathlib import Path

from art import FULL, RESULT, SPEED, SPLIT, TIME, backdrop, fractions
from draw import WHITE
from slanted import LIGHT, MARGIN, cell, numerals
from sport_panel import Panel as SportPanel


class Panel(SportPanel):
    def __init__(self):
        super().__init__(Path(__file__).resolve().parents[1] / "page/template.xml")

    def generate(self, target):
        for i, band in enumerate((FULL, SPLIT)):
            self.add(55600+6*i, (backdrop(band, miles, j) for miles in (False, True) for j in range(3)))
            self.add(55612+64*i, band.states())
            self.split = bool(i)
            self.place(200+i, 55600+6*i, 0, 0)
        self.split = False
        self.add(55740, numerals(TIME))
        self.add(55752, fractions(TIME, WHITE, True))
        self.add(55763, numerals(SPEED))
        for base, color in ((55775, WHITE), (55798, LIGHT)):
            self.add(base, numerals(RESULT, color))
            self.add(base+12, fractions(RESULT, color))
        self.readings()
        for i, band in enumerate((FULL, SPLIT)):
            self.split = bool(i)
            for sector in range(band.sectors):
                self.place(209+8*i+sector, 55612+64*i+8*sector, 4+band.box(sector)[0], 252)
        return self.save(target)

    def readings(self):
        for i in range(2):
            left = 8+i*cell(TIME)-MARGIN
            top = 210-self.images[55740].height
            self.place(202+i, 55751 if i else 55750, left, top)
            self.place(204+i, 55762, left+cell(TIME), top)
        for i in range(3):
            self.place(206+i, 55774 if i else 55773, 534-(i+1)*cell(SPEED), 210-self.images[55763].height)
            for j, right in enumerate((880, 986)):
                model = 225+8*i+4*j
                base = 55798 if j else 55775
                top = 86+60*i-self.images[base].height
                left = right-round(1.45*cell(RESULT))-MARGIN
                for k in range(3):
                    self.place(model+k, base+(11 if k else 10), left-(1+k)*cell(RESULT), top)
                self.place(model+3, base+22, left, top)
        self.move(range(202, 206), 0, 0)
        self.move(range(206, 209), 50, 0)
