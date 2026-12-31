# SPDX-License-Identifier: GPL-3.0-only
# installed temperature images and their positions on the two screens
from pathlib import Path

from art import AIR, BARS, HIGHER, backdrop, fan_label, states, units
from PIL import Image

from slanted import LIGHT, MARGIN, RED, cell, numerals
from sport_panel import Panel as SportPanel
import split_screen


class Panel(SportPanel):
    def __init__(self, manual=False):
        super().__init__(Path(__file__).resolve().parents[1] / "page/template.xml")
        self.manual = manual

    def band(self, bar, model, base, left, top):
        for i in range(bar.sectors):
            self.place(model+i, base+8*i, left+bar.box(i)[0], top)

    def digits(self, model, base, left, baseline, step):
        for i in range(3):
            self.place(model+i, base+(11 if i else 10), left+i*step-MARGIN, baseline-self.images[base].height+4)

    def charge_air(self):
        self.add(55058, AIR.states())
        self.add(55150, numerals(80))
        self.add(55162, numerals(80, RED))
        self.digits(233, 55150, 930-cell(80), 104, -cell(80))
        self.band(AIR, 236, 55058, 752, 126)

    def fan(self, model, baseline):
        self.add(55178, numerals(38))
        self.add(55190, [fan_label(), Image.new("RGBA", (252, 30))])
        self.place(model+3, 55190, 752, baseline-22)
        self.digits(model, 55178, 975-cell(38), baseline, -cell(38))

    # a manual car has charge air on the third bar
    def generate(self, target):
        first = 55500 if self.manual else 55000
        self.add(first, (backdrop(w, f, self.manual) for w in (1024, split_screen.WIDTH) for f in (False, True)))
        self.add(55010, BARS[0].states())
        self.add(55100, numerals(66))
        self.add(55112, numerals(66, LIGHT))
        self.add(55124, numerals(66, RED))
        self.add(55136, units())
        self.add(55174, states())
        self.place(200, first, 0, 0)
        self.split = True
        self.place(201, first+2, 0, 0)
        self.split = False
        for i, bar in enumerate(BARS):
            self.band(bar, 202+6*i, 55010, 188, 42+122*i)
            self.digits(221+4*i, 55100, 10, 92+122*i, cell(66))
            self.place(224+4*i, 55136, 10+cell(66), 68+122*i)
        self.move(range(202, 220), 0, 0)
        self.move(range(221, 233), 0, 0)
        self.place(220, 55174, 764, 268 - (HIGHER if self.manual else 0))
        if not self.manual:
            self.charge_air()
        self.fan(233 if self.manual else 241, 100 if self.manual else 205)
        return self.save(target)
