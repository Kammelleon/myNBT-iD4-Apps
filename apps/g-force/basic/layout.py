# SPDX-License-Identifier: GPL-3.0-only
# image ids and positions for the full and split layouts
from pathlib import Path

from art import backdrop, brake, decimals, place_decimal, sides, split_backdrop, steering
from draw import RED, WHITE, glyphs, track
from sport_panel import Panel as SportPanel


class Panel(SportPanel):
    def __init__(self):
        super().__init__(Path(__file__).resolve().parents[1] / "page/template.xml")

    def generate(self, target):
        self.add(55000, [backdrop()])
        self.place(200, 55000, 0, 0)
        arms = list(track([WHITE]*16+[RED]*4, 138, 18, 0, 2, 16))
        for i, (x, y, angle) in enumerate(((73, 177, 180), (229, 177, 0), (211, 195, 270), (211, 39, 90))):
            self.add(55001+21*i, (im.rotate(angle, expand=True) for im in arms))
            self.place(201+i, 55001+21*i, x, y)
        self.add(55085, track([WHITE]*30, 257, 16, 4, 3))
        self.place(205, 55085, 763, 89)
        self.add(55116, steering())
        self.place(206, 55131, 763, 205)
        self.add(55147, glyphs(29, 60))
        self.add(55159, decimals(30, 64, WHITE))
        self.add(55172, decimals(16, 34, WHITE))
        self.add(55185, decimals(16, 34, RED))
        self.add(55198, sides(["", "LEFT", "RIGHT", "STRAIGHT", "", "BRAKING", "ACCELERATING", "STEADY"], 160, 17, 2))
        for i in range(2):
            place_decimal(self, 207+5*i, 55159, 570, 69+98*i, 30, 64)
            self.place(211+5*i, 55198+4*i, 532, 76+98*i)
        for i in range(4):
            place_decimal(self, 217+4*i, 55172, 488+148*(i%2), 286+44*(i//2), 16, 34)
        for i in range(3):
            self.place(233+i, 55158 if i else 55157, 970-29*i, 17)
            self.place(236+i, 55158 if i else 55157, 916-29*i, 133)
        self.add(55206, sides(["", "LEFT", "RIGHT"], 52, 20, 0))
        self.place(239, 55206, 968, 168)
        self.add(55209, brake())
        self.place(240, 55209, 763, 283)
        self.beside_split_screen()
        return self.save(target)

    # throttle, steering and brake have no room there
    def beside_split_screen(self):
        self.split = True
        self.add(55212, [split_backdrop()])
        self.place(241, 55212, 0, 0)
        self.move(range(201, 205), -46, 5)
        for i, dy in enumerate((29, 35)):
            self.move(range(207+5*i, 211+5*i), -190, dy)
            self.move([211+5*i], -30, dy-28)
        for i in range(4):
            self.move(range(217+4*i, 221+4*i), -30 if i % 2 else -40, 26)
