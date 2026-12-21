# SPDX-License-Identifier: GPL-3.0-only
# the Boost page keeps its own focus and unit settings with both sets of blade images
from pathlib import Path

from art import BARS, PITCH, backdrop, digits, units
from slanted import MARGIN
from sport_panel import Panel as ImagePanel
import split_screen


class Panel(ImagePanel):
    def __init__(self):
        super().__init__(Path(__file__).resolve().parents[1] / "page/template.xml")

    def generate(self, target):
        for i, (width, bar) in enumerate(zip((1024, split_screen.WIDTH), BARS)):
            self.add(55000+4*i, (backdrop(width, bar, p, t) for t in (False, True) for p in (False, True)))
            self.add(55010+64*i, bar.states())
            self.split = bool(i)
            self.place(31+i, 55000+4*i, 0, 0)
        self.add(55140, digits())
        self.add(55172, units())
        for row in range(2):
            first = 33+21*row
            y = 188*row
            for i, bar in enumerate(BARS):
                self.split = bool(i)
                for sector in range(bar.sectors):
                    self.place(first+8*i+sector, 55010+64*i+8*sector, 4+bar.box(sector)[0], y+106)
                for j in range(4):
                    self.place(first+16+j, 55151 if j else 55150, 10+j*PITCH-MARGIN, y+92-self.images[55150].height)
                self.place(first+20, 55172+8*row, 10+PITCH, y+60)
        return self.save(target)
