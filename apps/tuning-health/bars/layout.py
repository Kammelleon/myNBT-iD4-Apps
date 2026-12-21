# SPDX-License-Identifier: GPL-3.0-only
# installed Health images and the positions of actual, target and signed difference
from pathlib import Path

from art import ACTUAL, LEFT, SMALL, TEMP, backdrop, ceiling, glyphs, levels, markers
from slanted import LIGHT, MARGIN, RED, cell
from sport_panel import Panel as SportPanel
import split_screen


class Panel(SportPanel):
    def __init__(self):
        super().__init__(Path(__file__).resolve().parents[1] / "page/template.xml")

    def digits(self, model, base, size, count, right, baseline, decimal=False):
        pitch = cell(size)
        for i in range(count):
            x = right - (i+1)*pitch - (max(8, pitch//3) if decimal and i >= 2 else 0)
            self.place(model+i, base+(11 if i else 10), x-MARGIN, baseline-size+6)

    def generate(self, target):
        self.add(55000, (backdrop(1024, psi, f) for f in (False, True) for psi in (False, True)))
        self.add(55004, (backdrop(split_screen.WIDTH, psi, False) for psi in (False, True)))
        self.add(55010, glyphs(ACTUAL))
        self.add(55036, glyphs(SMALL))
        self.add(55062, glyphs(SMALL, RED))
        self.add(55088, glyphs(TEMP))
        self.add(55114, glyphs(TEMP, LIGHT))
        self.add(55140, glyphs(TEMP, RED))
        self.add(55170, levels())
        self.add(55210, markers())
        self.add(55312, ceiling())
        self.place(31, 55000, 0, 0)
        self.split = True
        self.place(32, 55004, 0, 0)
        self.split = False
        for i, (model, count) in enumerate(((33, 4), (47, 3), (59, 3))):
            y = 32 + 122*i
            self.digits(model, 55010, ACTUAL, count, 136 if not i else 110, y+60, i != 1)
            self.digits(model+count, 55036, SMALL, count, 678, y+46, i != 1)
            self.digits(model+2*count, 55036, SMALL, 4, 420, y-2, i != 1)
            self.place(model+2*count+4, 55170, LEFT, y+10)
            self.place(model+2*count+5, 55210, LEFT-8, y+2)
            self.digits(71+3*i, 55088, TEMP, 3, 960, 86+112*i)
        self.place(80, 55312, 610, 84)
        self.move(range(33, 71), 0, 0)
        self.move([80], 0, 0)
        return self.save(target)
