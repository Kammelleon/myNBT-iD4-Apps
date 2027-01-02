# SPDX-License-Identifier: GPL-3.0-only
# the dial with the pressure in it, and its lowest and highest value in large figures
from art import CENTER, DIAL, RIGHT, ROWS, TOP, backdrops, tile
from drawn_panel import DrawnPanel
from numbers_row import Glyphs

NOW, EXTREMES = Glyphs(84), Glyphs(74)
DIALS = 55120


class Panel(DrawnPanel):
    def generate(self, target):
        self.frame(backdrops(), (296, 32, 19), (388, 30))
        self.level(DIALS, DIAL, TOP)
        self.aim(DIALS, DIAL, tile, TOP, (CENTER[0] - 95, 322))
        middle = CENTER[0] + (2 * NOW.cell + NOW.narrow) // 2, CENTER[0] + NOW.cell
        self.pressures(NOW, EXTREMES, [(*middle, 226), *((RIGHT, RIGHT, y) for y in ROWS)])
        return self.save(target)
