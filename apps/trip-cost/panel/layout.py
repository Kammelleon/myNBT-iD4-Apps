# SPDX-License-Identifier: GPL-3.0-only
# image ids and positions of Trip Cost for the full and split layouts, as page/models.hpp selects them
from pathlib import Path
import xml.etree.ElementTree as ET

from art import backdrop, buttons, cost_bar, digits, split_backdrop, units
from draw import LIGHT
from sport_panel import Panel as SportPanel


class Panel(SportPanel):
    def __init__(self):
        super().__init__(Path(__file__).resolve().parents[1] / "page/template.xml")

    # the whole digits from the last one on, then the one behind the point and, for cents, one more
    def cells(self, model, base, whole, right, baseline, behind=0):
        width, size = self.images[base].size
        y = baseline - size + 4
        places = [(model+whole+1, base+11, width)] if behind == 2 else []
        places += [(model+whole, base+22, self.images[base+22].width)] if behind else []
        places += [(model+i, base + (11 if i else 10), width) for i in range(whole)]
        for cell, image, room in places:
            right -= room
            self.place(cell, image, right, y)

    def generate(self, target):
        self.add(55000, [backdrop()])
        self.add(55001, digits(43, 92))
        self.add(55024, digits(27, 56))
        self.add(55047, digits(23, 48))
        self.add(55070, digits(27, 56, LIGHT))
        self.add(55093, cost_bar(682))
        self.add(55134, cost_bar(644))
        self.add(55175, units(("€/100 KM", "€/100 MI"), 70))
        self.add(55177, units(("KM", "MI"), 30))
        self.add(55179, units(("L", "GAL"), 44))
        self.add(55181, buttons())
        self.add(55183, [split_backdrop()])
        models = self.tree.find(".//models")
        for index, model in enumerate((28, 29)):
            ET.SubElement(models, "imageIdModel", id=str(model), imageId=str(55181 + index))
        self.place(31, 55000, 0, 0)
        self.cells(32, 55001, 4, 674, 112, 2)
        self.cells(38, 55024, 2, 626, 190, 1)
        self.place(41, 55175, 632, 169)
        self.place(42, 55093, 18, 205)
        self.cells(43, 55047, 2, 99, 350, 1)
        self.place(46, 55175, 105, 329)
        self.cells(47, 55047, 5, 379, 350)
        self.place(52, 55177, 385, 329)
        self.cells(53, 55047, 4, 635, 350, 1)
        self.place(58, 55179, 641, 329)
        for model, whole, baseline in ((59, 2, 96), (63, 3, 216)):
            self.cells(model, 55024, whole, 912, baseline, 2)
        self.cells(68, 55070, 1, 912, 336, 2)
        self.beside_split_screen()
        return self.save(target)

    # the fuel used, the cost per hour and the full tank have no room there
    def beside_split_screen(self):
        self.split = True
        self.place(71, 55183, 0, 0)
        self.place(72, 55134, 18, 205)
        self.move(range(32, 42), -38, 0)
        self.move(range(43, 53), 0, 0)
        self.move(range(68, 71), 604 - 912, 350 - 336)
