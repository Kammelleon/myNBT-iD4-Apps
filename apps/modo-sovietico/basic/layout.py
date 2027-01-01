# SPDX-License-Identifier: GPL-3.0-only
# the dial on the left, one row for each comparison beside it
from art import (ACTUAL, BAR, BAR_LEFT, CENTER, DIAL, EXTREME_BASELINE, EXTREMES, FIRST, LOOK, PITCH, RIGHT, TOP,
                 backdrop)
from drawn_panel import DrawnPanel
from looks import marks

DIALS = 56300


class Panel(DrawnPanel):
    def __init__(self):
        super().__init__(LOOK, (62, 32, 48, 22))

    def generate(self, target):
        self.begin(backdrop, DIALS, DIAL, TOP)
        self.pressures((CENTER[0] + 36, 122), *((right, EXTREME_BASELINE) for _, _, right in EXTREMES))
        self.levels(LOOK.compared(*BAR), marks(*BAR, 5))
        for i in range(3):
            y = FIRST + PITCH * i
            self.comparison(i, (ACTUAL, y + 46), (BAR_LEFT + 104, y + 1), (RIGHT, y + 1), (BAR_LEFT, y + 11),
                            (BAR_LEFT - 6, y + 6))
        return self.end(target, (BAR_LEFT + 108, FIRST - 14))
