# SPDX-License-Identifier: GPL-3.0-only
# the Performance images and their model positions
from pathlib import Path

from art import backdrop, rpm_numbers, torque_caption, torque_numbers, FULL, LOOKS, NM_STEPS, RPM_LIMITS
from art import RPM_DIAL, SIZE, SPLIT, TOP
from dial import SECTORS
from slanted import MARGIN, RED, cell, numerals
from sport_panel import Panel as SportPanel
import split_screen

HERE = Path(__file__).resolve().parent
STATES = 8


class Panel(SportPanel):
    def __init__(self):
        super().__init__(HERE.parent / "page/template.xml")

    # both rows of a centered number, as page/models.hpp fills them; the page sends only what differs from an empty
    # page, so the installed images are those of a missing reading: a dash in the middle of the odd row
    def number(self, model, base, cells, size, x, baseline):
        height = self.images[base].height
        for row in range(2):
            count = cells - row
            for i in range(count):
                left = round(x + (i - count/2) * cell(size)) - MARGIN
                dash = count % 2 and i == count // 2
                self.place(model + row*cells + i, base + (10 if dash else 11), left, baseline - height + 4)

    # the ring's sectors for one dial
    def ring(self, model, x):
        for sector in range(SECTORS):
            left, top, _, _ = RPM_DIAL.box(sector)
            self.place(model + sector, 55010 + sector*STATES, x + left, TOP + top)

    def generate(self, target):
        self.add(55000, (backdrop(1024, FULL, *look) for look in LOOKS))
        self.add(55004, (backdrop(split_screen.WIDTH, SPLIT, *look) for look in LOOKS))
        self.add(55010, RPM_DIAL.states())
        self.add(55100, (rpm_numbers(limit) for limit in RPM_LIMITS))
        self.add(55104, (torque_numbers(limit) for limit in NM_STEPS))
        self.add(55112, (torque_numbers(limit, True) for limit in NM_STEPS))
        self.add(55120, (torque_caption(text) for text in ("NM", "LB-FT")))
        for base, size in ((55130, 70), (55145, 132), (55160, 54), (55175, 50)):
            self.add(base, numerals(size))
        self.add(55190, numerals(50, RED))
        # iDrive draws in this order, so both backdrops come before anything that lies on them
        self.place(31, 55000, 0, 0)
        self.split = True
        self.place(32, 55004, 0, 0)
        for self.split, spots in ((False, FULL), (True, SPLIT)):
            self.dashboard(spots)
        self.split = False
        return self.save(target)

    def dashboard(self, spots):
        left, right = spots["dials"]
        self.ring(33, left)
        self.ring(41, right)
        self.place(49, 55102, left, TOP)
        self.place(50, 55107, right, TOP)
        self.place(51, 55120, right + SIZE//2 - 45, 216)
        self.number(52, 55130, 4, 70, left + SIZE/2, 208)
        self.number(59, 55130, 4, 70, right + SIZE/2, 208)
        x, baseline, _ = spots["speed"]
        if self.split:
            self.number(71, 55160, 3, 54, x, baseline)
        else:
            self.number(66, 55145, 3, 132, x, baseline)
        self.number(76, 55175, 3, 50, *spots["coolant"])
        self.number(81, 55175, 3, 50, *spots["oil"])
