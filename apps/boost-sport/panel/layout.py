# SPDX-License-Identifier: GPL-3.0-only
# the Boost images and their model positions
from pathlib import Path

import bars
from art import background, NM_STEPS, RPM_LIMITS, scale_labels
from sport_panel import Panel as SportPanel


class Panel(SportPanel):
    def __init__(self):
        super().__init__(Path(__file__).resolve().parents[1] / "page/template.xml")

    def generate(self, target):
        self.add(55000, [background()])
        self.place(31, 55000, 0, 0)
        self.number(32, 55001, 18, 114, 56, 118, (49, "RPM"))
        self.number(36, 55017, 548, 117, 30, 64)
        self.number(39, 55029, 18, 280, 36, 76, (50, "NM"))
        self.number(43, 55045, 917, 73, 28, 60)
        for i in range(3):
            self.place(46+i, 55055 if i == 0 else 55056, 973-i*28, 203)
        self.add(55100, bars.rpm())
        self.add(55300, bars.torque())
        self.add(55200, bars.temperatures())
        self.place(51, 55100, 14, 136)
        self.place(52, 55300, 15, 302)
        self.place(53, 55200, 763, 90)
        self.place(54, 55200, 763, 276)
        self.add(55160, (scale_labels(limit, True) for limit in RPM_LIMITS))
        self.add(55164, (scale_labels(limit, False) for limit in NM_STEPS))
        self.place(55, 55162, 18, 177)
        self.place(56, 55165, 18, 331)
        return self.save(target)
