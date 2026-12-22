# SPDX-License-Identifier: GPL-3.0-only
# image ids and positions for the full and split layouts
from pathlib import Path

from art import backdrop, captions, consumption, digits, split_backdrop, tank
from draw import GRAY, LIGHT, RED, WHITE, track
import unit_labels
from sport_panel import Panel as SportPanel


class Panel(SportPanel):
    def __init__(self):
        super().__init__(Path(__file__).resolve().parents[1] / "page/template.xml")

    def cells(self, model, base, count, right, baseline, fraction=False, group=False):
        width, size = self.images[base].size
        y = baseline-size+4
        if fraction:
            right -= self.images[base+22].width
            self.place(model+count, base+22, right, y)
        for i in range(count):
            right -= width + (7 if group and i == 3 else 0)
            self.place(model+i, base+(11 if i else 10), right, y)

    def generate(self, target):
        self.add(55000, [backdrop()])
        self.place(31, 55000, 0, 0)
        self.add(55001, digits(30, 64, WHITE))
        self.add(55024, digits(23, 48, WHITE))
        self.add(55047, digits(27, 56, WHITE))
        self.add(55070, digits(27, 56, LIGHT))
        self.add(55093, captions(82, [("L/100 KM", GRAY), ("L/H", GRAY)], 20, 0))
        self.add(57026, captions(82, [("MPG", GRAY), ("KM/L", GRAY), ("GAL/H", GRAY)], 20, 0))
        self.add(55095, captions(118, [("", WHITE), ("RESERVE", RED)], 20))
        self.add(55097, tank())
        self.add(55138, consumption())
        self.cells(32, 55001, 3, 621, 78, True)
        self.place(36, 55094, 627, 57)
        self.place(37, 55138, 18, 93)
        self.cells(38, 55001, 2, 144, 187)
        self.place(40, 55095, 194, 166)
        self.cells(41, 55001, 4, 670, 187)
        self.place(45, 55097, 18, 202)
        self.cells(46, 55024, 2, 99, 346, True)
        self.cells(49, 55024, 3, 334, 346)
        self.cells(52, 55024, 6, 653, 346, group=True)
        self.cells(58, 55047, 3, 997, 78, True)
        self.cells(62, 55047, 3, 997, 194)
        self.cells(65, 55047, 3, 997, 310, True)
        unit_labels.add(self)
        self.beside_split_screen()
        return self.save(target)

    # average speed, outside temperature, battery and cabin have no room there
    def beside_split_screen(self):
        self.split = True
        self.add(56000, [split_backdrop()])
        self.place(71, 56000, 0, 0)
        self.add(56001, track([LIGHT]*40, 644, 20, 5, 3))
        self.add(56042, tank(644))
        self.place(69, 56001, 18, 93)
        self.place(70, 56042, 18, 210)
        self.move(range(32, 37), -47, 0)
        self.move([38, 39], 0, 8)
        self.move(range(41, 45), -42, 8)
        self.move(range(46, 49), 101, -6)
        self.move(range(52, 58), -25, -6)
        unit_labels.add_split(self)
