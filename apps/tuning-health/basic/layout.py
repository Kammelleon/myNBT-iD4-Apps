# SPDX-License-Identifier: GPL-3.0-only
# installed images and positions for Health
from pathlib import Path

from art import CELLS, MODELS, backdrop, hundreds, markers, messages, numerals, split_backdrop
from draw import BLUE, LIGHT, RED, WHITE, track
from sport_panel import Panel as SportPanel


class Panel(SportPanel):
    def __init__(self):
        super().__init__(Path(__file__).resolve().parents[1] / "page/template.xml")

    def cells(self, model, base, count, right, y, pitch, decimal, lead=None):
        for i in range(count):
            if lead and i == 2:
                self.place(model+i, lead+31, right - (i+2)*pitch, y)
                continue
            x = right - (i+1)*pitch - (pitch//3 if decimal and i >= 2 else 0)
            self.place(model+i, base + (10 if i == 0 else 11), x, y)

    # the differences and the temperatures have no room there
    def beside_split_screen(self):
        self.split = True
        self.add(55373, [split_backdrop()])
        self.place(90, 55373, 0, 0)
        self.add(55374, track([BLUE]*15 + ["#2f8ae0"]*15, 648, 22, 5, 3))
        self.add(55405, track([RED]*30, 648, 22, 5, 3))
        self.add(55436, markers(644))
        for i, (m, n) in enumerate(zip(MODELS, CELLS)):
            self.move(range(m, m+n), 264, 2*i-16)
            self.move(range(m+n, m+2*n), 260, 2*i+36)
            self.place(84+i, 55374, 16, 100+114*i)
            self.place(87+i, 55436, 12, 94+114*i)
        self.move([82], -37, 0)
        self.move([83], 219, 12)

    def generate(self, target):
        self.add(55000, [backdrop()])
        self.place(31, 55000, 0, 0)
        self.add(55001, numerals(34, 72, WHITE))
        self.add(55027, numerals(12, 24, WHITE))
        self.add(55053, numerals(12, 24, RED))
        self.add(55079, numerals(28, 60, WHITE))
        self.add(55105, track([BLUE]*15 + ["#2f8ae0"]*15, 426, 22, 5, 3))
        self.add(55136, track([RED]*30, 426, 22, 5, 3))
        self.add(55167, markers(421))
        for i, color in enumerate((BLUE, LIGHT, RED)):
            self.add(55269+33*i, track([color]*32, 257, 14, 0, 2))
        self.add(55368, messages())
        self.add(55620, hundreds(34, 72, WHITE))
        self.add(55653, hundreds(12, 24, WHITE))
        for i in range(3):
            y, m, n = 44 + 112*i, MODELS[i], CELLS[i]
            self.cells(m, 55001, n, 166, y-6, 34, i != 1, 55620 if i == 1 else None)
            self.cells(m+n, 55027, n, 402, y-14, 12, i != 1, 55653 if i == 1 else None)
            self.cells(m+2*n, 55027, 4, 696, y-14, 12, i != 1)
            self.place(m+2*n+4, 55105, 273, y+19)
            self.place(m+2*n+5, 55167, 269, y+13)
            self.cells(70+4*i, 55079, 3, 1001, 16+116*i, 28, False)
            self.place(73+4*i, 55269, 763, 89+116*i)
        self.place(82, 55368, 449, 0)
        self.place(83, 55371, 409, 30)
        self.beside_split_screen()
        self.add(55600, [backdrop(True), backdrop(False, True), backdrop(True, True), split_backdrop(True)])
        self.add(55604, (backdrop(psi, hot, True) for hot in (False, True) for psi in (False, True)))
        self.add(55608, [split_backdrop(False, True), split_backdrop(True, True)])
        return self.save(target)
