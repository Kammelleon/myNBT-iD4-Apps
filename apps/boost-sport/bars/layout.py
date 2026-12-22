# SPDX-License-Identifier: GPL-3.0-only
# the images and model positions of the design with two bars
from pathlib import Path

from PIL import Image

from art import FULL, LEFT, NM_STEPS, ROWS, RPM_BAR, RPM_LIMITS, SPEED, SPLIT, TEMPERATURE, VALUE
from art import backdrop, rpm_numbers, torque_numbers, unit
from dial import SECTORS
from slanted import MARGIN, RED, cell, numerals
from sport_panel import Panel as SportPanel
import split_screen

HERE = Path(__file__).resolve().parent
STATES = 8
DASH, BLANK = 10, 11


class Panel(SportPanel):
    def __init__(self):
        super().__init__(HERE.parent / "page/template.xml")

    # the page sends only what differs from an empty page, so every number is installed as a missing one
    def glyph(self, model, base, size, x, baseline, dash):
        image = base + (DASH if dash else BLANK)
        self.place(model, image, round(x) - MARGIN, baseline - self.images[image].height + 4)

    # from the left, with its unit image last
    def measured(self, model, base, cells, size, units, x, baseline):
        for i in range(cells):
            self.glyph(model+i, base, size, x + i*cell(size), baseline, i == 0)
        self.place(model + cells, units, x + cell(size), baseline - 24)

    def centered(self, model, base, cells, size, x, baseline):
        for row in range(2):
            count = cells - row
            for i in range(count):
                self.glyph(model + row*cells + i, base, size, x + (i - count/2) * cell(size), baseline,
                           count % 2 and i == count // 2)

    def generate(self, target):
        speeds = ("km/h", "mph")
        self.add(55000, (backdrop(1024, FULL, speed) for speed in speeds))
        self.add(55002, (backdrop(split_screen.WIDTH, SPLIT, speed) for speed in speeds))
        self.add(55004, [Image.new("RGBA", (8, 8))])
        self.add(55010, RPM_BAR.states())
        self.add(55100, (rpm_numbers(limit) for limit in RPM_LIMITS))
        self.add(55104, (torque_numbers(limit) for limit in NM_STEPS))
        self.add(55112, (torque_numbers(limit, True) for limit in NM_STEPS))
        self.add(55130, numerals(VALUE))
        self.add(55142, unit("rpm", VALUE, 28, 4))
        self.add(55146, unit(("Nm", "lb-ft"), VALUE, 28, 4))
        self.add(55160, numerals(SPEED))
        self.add(55180, numerals(TEMPERATURE))
        self.add(55192, unit(("°C", "°F"), TEMPERATURE, 26, 3))
        self.add(55200, numerals(TEMPERATURE, RED))
        # iDrive draws in this order, so both backdrops come before anything that lies on them
        self.place(31, 55000, 0, 0)
        self.split = True
        self.place(32, 55002, 0, 0)
        for self.split, spots in ((False, FULL), (True, SPLIT)):
            self.dashboard(spots)
        self.split = False
        return self.save(target)

    def dashboard(self, spots):
        for (baseline, top, foot), bar, numbers, value, units in zip(
                ROWS, (33, 41), ((49, 55102), (50, 55107)), (51, 56), (55142, 55146)):
            for sector in range(SECTORS):
                self.place(bar + sector, 55010 + sector*STATES, LEFT + RPM_BAR.box(sector)[0], top)
            self.place(*numbers, LEFT, foot)
            self.measured(value, 55130, 4, VALUE, units, 12, baseline)
        if self.split:
            for i in range(3):
                self.glyph(66 + i, 55130, VALUE, 602 - (i+1) * cell(VALUE), ROWS[0][0], i == 0)
            self.place(69, 55004, 0, 0)
        else:
            self.centered(61, 55160, 3, SPEED, 870, 164)
        for model, name in ((70, "coolant"), (74, "oil")):
            self.measured(model, 55180, 3, TEMPERATURE, 55192, *spots[name])
