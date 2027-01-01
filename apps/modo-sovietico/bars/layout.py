# SPDX-License-Identifier: GPL-3.0-only
# the long bar on top, below it one row for each comparison
from art import (ACTUAL, BAND, BAR, BAR_LEFT, BASELINE, CAPTIONS, EXTREMES, FIRST, LOOK, NOW_RIGHT, PITCH, RIGHT, SPOT,
                 backdrop)
from drawn_panel import DrawnPanel
from looks import marks

BANDS = 56500


class Panel(DrawnPanel):
    def __init__(self):
        super().__init__(LOOK, (50, 32, 46, 22))

    def generate(self, target):
        self.begin(backdrop, BANDS, BAND, SPOT)
        self.pressures((NOW_RIGHT, BASELINE), *((right, BASELINE) for _, _, right in EXTREMES))
        self.levels(LOOK.compared(*BAR), marks(*BAR, 11))
        for i in range(3):
            y = FIRST + PITCH * i
            self.comparison(i, (ACTUAL, y), (RIGHT, y - 11), (RIGHT, y + 12), (BAR_LEFT, y - 22),
                            (BAR_LEFT - 6, y - 27))
        return self.end(target, (CAPTIONS + 52, FIRST - 26))
