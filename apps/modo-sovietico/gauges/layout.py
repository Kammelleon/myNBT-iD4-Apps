# SPDX-License-Identifier: GPL-3.0-only
# the large dial on the left, three small ones beside it with their targets and differences below
from art import (CENTER, DIAL, DIFFERENCE, EXTREME_BASELINE, EXTREMES, FIRST, LOOK, PITCH, RING_TOP, SIZE, TARGET, TOP,
                 backdrop, pointers, rings)
from drawn_panel import DrawnPanel

DIALS = 56400


class Panel(DrawnPanel):
    def __init__(self):
        super().__init__(LOOK, (60, 32, 46, 22))

    def generate(self, target):
        self.begin(backdrop, DIALS, DIAL, TOP)
        self.pressures((CENTER[0] + 36, 122), *((right, EXTREME_BASELINE) for _, _, right in EXTREMES))
        self.levels(rings(), pointers())
        for i in range(3):
            left, right = FIRST + PITCH * i, FIRST + PITCH * i + SIZE - 12
            self.comparison(i, (left + SIZE // 2 + 38, RING_TOP + 84), (right, TARGET + 1), (right, DIFFERENCE + 1),
                            (left, RING_TOP), (left, RING_TOP))
        return self.end(target, (FIRST + 56, TARGET - 14))
