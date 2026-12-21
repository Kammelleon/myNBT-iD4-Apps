# SPDX-License-Identifier: GPL-3.0-only
# installed temperature images and their positions on the two screens
from pathlib import Path

from art import AIR, BARS, backdrop, label, states, units
from slanted import LIGHT, MARGIN, RED, cell, numerals
from sport_panel import Panel as SportPanel
import split_screen


class Panel(SportPanel):
    def __init__(self):
        super().__init__(Path(__file__).resolve().parents[1] / "page/template.xml")

    def band(self, bar, model, base, left, top):
        for i in range(bar.sectors):
            self.place(model+i, base+8*i, left+bar.box(i)[0], top)

    def digits(self, model, base, left, baseline, step):
        for i in range(3):
            self.place(model+i, base+(11 if i else 10), left+i*step-MARGIN, baseline-self.images[base].height+4)

    def details(self):
        self.add(55199, (label(c, 24, 32, 3) for c in "0123456789− :"))
        self.add(55212, (label(c, 18, 22, 2) for c in "0123456789− +."))
        self.add(55226, (label(c, 80, 22) for c in ("°C/min", "")))
        self.add(55354, [label("°F/min", 80, 22)])
        for i in range(5):
            self.place(221+i, 55210 if i else 55209, 980-19*i, 240)
            self.place(226+i, 55223, 542+13*i, 258)
        self.place(231, 55227, 610, 258)

    def generate(self, target):
        self.add(55000, (backdrop(w, f) for w in (1024, split_screen.WIDTH) for f in (False, True)))
        self.add(55010, BARS[0].states())
        self.add(55058, AIR.states())
        self.add(55100, numerals(66))
        self.add(55112, numerals(66, LIGHT))
        self.add(55124, numerals(66, RED))
        self.add(55136, units())
        self.add(55150, numerals(80))
        self.add(55162, numerals(80, RED))
        self.add(55174, states())
        self.place(200, 55000, 0, 0)
        self.split = True
        self.place(201, 55002, 0, 0)
        self.split = False
        for i, bar in enumerate(BARS):
            self.band(bar, 202+6*i, 55010, 188, 42+122*i)
            self.digits(232+4*i, 55100, 10, 92+122*i, cell(66))
            self.place(235+4*i, 55136, 10+cell(66), 68+122*i)
        self.move(range(202, 220), 0, 0)
        self.move(range(232, 244), 0, 0)
        self.place(220, 55174, 764, 268)
        self.digits(244, 55150, 930-cell(80), 104, -cell(80))
        self.band(AIR, 247, 55058, 752, 126)
        self.details()
        return self.save(target)
