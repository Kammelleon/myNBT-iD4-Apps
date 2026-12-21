# SPDX-License-Identifier: GPL-3.0-only
# Acceleration images and model positions for a bar across the full or split screen
from pathlib import Path

from art import ELAPSED, FULL, RESULT, ROWS, SPEED, SPLIT, backdrop, fractions, part_width, scales, titles
from dial import BLADES
from draw import WHITE
from slanted import LIGHT, MARGIN, cell, numerals
from sport_panel import Panel as SportPanel


class Panel(SportPanel):
    def __init__(self):
        super().__init__(Path(__file__).resolve().parents[1] / "page/template.xml")

    def assets(self):
        self.add(55600, (backdrop(split, miles) for miles in (False, True) for split in (False, True)))
        self.add(55604, titles())
        self.add(55610, scales(FULL))
        self.add(55616, scales(SPLIT))
        self.add(55622, FULL.states())
        self.add(55686, SPLIT.states())
        self.add(55750, numerals(ELAPSED))
        self.add(55762, fractions(ELAPSED))
        self.add(55773, numerals(SPEED))
        for base, color in ((55785, WHITE), (55808, LIGHT)):
            self.add(base, numerals(RESULT, color))
            self.add(base+12, fractions(RESULT, color))

    def glyph(self, model, image, x, baseline):
        self.place(model, image, x-MARGIN, baseline-self.images[image].height+4)

    def bar(self, model, base, band):
        for i in range(band.sectors):
            self.place(model+i, base+i*(BLADES+2), 4+band.box(i)[0], 252)

    def results(self):
        for i, baseline in enumerate(ROWS):
            for j, (base, right) in enumerate(((55785, 884), (55808, 994))):
                model = 228+8*i+4*j
                x = right-part_width(RESULT)
                for k in range(3):
                    self.glyph(model+k, base+11, x-(k+1)*cell(RESULT), baseline)
                self.glyph(model+3, base+22, x, baseline)

    def generate(self, target):
        self.assets()
        self.place(200, 55600, 0, 0)
        self.split = True
        self.place(201, 55601, 0, 0)
        self.place(204, 55616, 4, 299)
        self.bar(213, 55686, SPLIT)
        self.split = False
        self.place(202, 55604, 110, 0)
        self.place(203, 55610, 4, 299)
        self.bar(205, 55622, FULL)
        for i, (image, column) in enumerate(((55760, 0), (55761, 1), (55772, 1), (55772, 2))):
            self.glyph(221+i, image, 8 + column*cell(ELAPSED), 206)
        for i in range(3):
            self.glyph(225+i, 55784 if i else 55783, 540-(i+1)*cell(SPEED), 206)
        self.results()
        self.move([202, *range(221, 225)], 0, 0)
        self.move(range(225, 228), 50, 0)
        return self.save(target)
