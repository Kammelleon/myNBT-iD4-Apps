# SPDX-License-Identifier: GPL-3.0-only
# boost and torque on full-size gauges and a smaller pair beside the split screen
from pathlib import Path

from classic_gauge import CENTER, SECTORS, STEPS
from classic_page import MIDDLE, ClassicPage

GAUGES = ((240, 185), (131, 185)), ((660, 185), (389, 185))
# offsets in full and split, leaving room for three digits on either side of the torque scale
MARKS = (
    ((-58, 36), (-49, 36)), ((-55, -36), (-43, -30)), ((0, -74), (0, -63)), ((55, -36), (43, -30)),
)
ENDS = ((58, 36), (48, 36)), ((46, 36), (38, 36))


class Panel(ClassicPage):
    def __init__(self):
        super().__init__(Path(__file__).resolve().parents[1] / "page/template.xml")

    def pair(self, split, scale, base, first):
        self.add_gauge(base, scale)
        self.split = split
        for i, spots in enumerate(GAUGES):
            left, top = (round(at - CENTER * scale) for at in spots[split])
            self.place(first + i, base, left, top)
            for sector in range(SECTORS):
                dx, dy, _, _ = self.shape.box(sector)
                self.place(first + 2 + i * SECTORS + sector, base + 1 + sector * (STEPS + 2), left + dx, top + dy)
        self.split = False

    def generate(self, target):
        self.pair(False, 1, 55000, 31)
        self.pair(True, .86, 55100, 49)
        for i, spots in enumerate(GAUGES):
            for j, offsets in enumerate((*MARKS, ENDS[i])):
                marks = [(x + dx, y + dy) for (x, y), (dx, dy) in zip(spots, offsets)]
                self.word(67 + 5 * i + j, *marks, MIDDLE, 72, colour="grey")
            self.word(77 + i, *((x, y + 3) for x, y in spots), MIDDLE, 120)
            self.word(79 + i, *((x, y + 69) for x, y in spots), MIDDLE, 100, colour="grey")
            self.word(81 + i, *((x, 343) for x, _ in spots), MIDDLE, 160)
        return self.save(target)
