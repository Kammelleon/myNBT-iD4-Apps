# SPDX-License-Identifier: GPL-3.0-only
# the Health page's installed images and positions
from pathlib import Path

from art import RING, backdrop, bars, markers
from dial import BLADES
from draw import WHITE
from glyphs import actual, ceiling, degrees, small
from slanted import MARGIN, RED, cell
from sport_panel import Panel as SportPanel


class Panel(SportPanel):
    def __init__(self):
        super().__init__(Path(__file__).resolve().parents[1] / "page/template.xml")

    def pair(self, model, x, baseline):
        self.place(model, 55210, x-45, baseline-24)
        self.place(model+1, 55242, x-19, baseline-24)

    def comparison(self, i, left):
        for sector in range(RING.sectors):
            x, y, _, _ = RING.box(sector)
            self.place(33+i*6+sector, 55006+sector*(BLADES+2), left+x, 60+y)
        self.place(51+i, 55054, left, 60)
        for j in range(3):
            self.place(54+3*i+j, 55110 if j == 1 else 55111, left+69+(1-j)*cell(54), 148)
        if i == 1:
            self.place(82, 55111, left+69+2*cell(54), 148)
        self.pair(63+2*i, left+115, 280)

    def generate(self, target):
        self.add(55000, (backdrop(1024, 240, i%2, i//2) for i in range(4)))
        self.add(55004, (backdrop(690, 230, psi) for psi in (False, True)))
        self.add(55380, (backdrop(1024, 240, i%2, i//2, True) for i in range(4)))
        self.add(55384, (backdrop(690, 230, psi, False, True) for psi in (False, True)))
        self.add(55006, RING.states())
        self.add(55054, markers())
        self.add(55092, ceiling())
        self.add(55100, actual(WHITE))
        self.add(55700, actual(RED))
        self.add(55200, small(WHITE))
        self.add(55600, bars())
        self.add(55640, degrees(WHITE))
        self.add(55655, degrees(RED))
        self.place(31, 55000, 0, 0)
        self.split = True
        self.place(32, 55004, 0, 0)
        for self.split, pitch in ((False, 240), (True, 230)):
            for i in range(3):
                self.comparison(i, i*pitch)
            self.place(81, 55092, 149, 261)
        self.split = False
        for i in range(3):
            y = 84+108*i
            for j in range(3):
                x = 966-(j+1)*cell(54)-MARGIN
                self.place(69+4*i+j, 55651 if j else 55650, x, y+4-self.images[55640].height)
            self.place(72+4*i, 55600, 756, y+14)
        return self.save(target)
