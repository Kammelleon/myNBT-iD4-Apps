# SPDX-License-Identifier: GPL-3.0-only
# the images and models that Basic, M Gauges and M Bars share; ../drawn/drawn.hpp has the same order
from pathlib import Path

from PIL import Image

from compact import Compact
import shared_parts as parts
from slanted import flat
from sport_panel import Panel

PAGE = Path(__file__).resolve().parents[1] / "page/template.xml"
PANELS, COLUMNS, STRIPS, NOW, EXTREMES = 55000, 55002, 55004, 55080, 55130
LARGE, SMALL, SMALL_RED = 55200, 55450, 55670
BARS, MARKS, HEAT, RPM, TORQUE, VERDICTS, CEILINGS = 55900, 55980, 56090, 56130, 56170, 56210, 56213
SECTORS, STATES, HUNDREDS = 8, 8, 90
VERDICT = 250, 24
VERDICT_SPOT = 684 - VERDICT[0], 0


class DrawnPanel(Panel):
    # sizes: of the pressure, its lowest and highest, every large number and every small one
    def __init__(self, look, sizes):
        super().__init__(PAGE)
        self.look = look
        self.now, self.extremes, self.large, self.small = (Compact(look.glyphs(size)) for size in sizes)
        self.red = Compact(look.glyphs(sizes[3], look.signal))

    # beside the split screen everything keeps its place, except the temperatures, which are not there
    def both(self, model, image, x, y):
        self.place(model, image, x, y)
        if x < parts.LEFT:
            self.move([model], 0, 0)

    def sayings(self):
        for text, color in (("", None), ("ON TARGET", self.look.soft), ("OUT OF TOLERANCE", self.look.signal)):
            image = Image.new("RGBA", VERDICT)
            self.look.text(image, text, VERDICT[0] - 4, 18, 17, "r", color)
            yield image

    def ceilings(self):
        for text in ("", "MAX"):
            image = Image.new("RGBA", (round(self.look.width("MAX", 13)) + 10, 18))
            self.look.text(image, text, 2, 15, 13, color=self.look.soft)
            yield image

    # backdrop: of the left side by its pressure unit; level: the first image and the shape of the pressure's own scale
    def begin(self, backdrop, level, shape, spot):
        self.add(PANELS, (flat(backdrop(psi), 48) for psi in (False, True)))
        self.add(COLUMNS, (flat(parts.column(self.look, hot), 48) for hot in (False, True)))
        self.add(STRIPS, (flat(parts.performance(self.look, i % 2, i // 2), 48) for i in range(4)))
        self.both(31, PANELS, 0, 0)
        self.place(32, COLUMNS, parts.LEFT, 0)
        self.both(33, STRIPS, 0, parts.STRIP)
        self.add(level, shape.states())
        for i in range(SECTORS):
            x, y = shape.box(i)[:2]
            self.both(34 + i, level + STATES * i, spot[0] + x, spot[1] + y)
        self.add(NOW, self.now.pressures())
        self.add(EXTREMES, self.extremes.pressures())
        self.add(LARGE, self.large.numbers(HUNDREDS))
        self.add(SMALL, self.small.numbers(signed=True))
        self.add(SMALL_RED, self.red.numbers(signed=True))

    # where the digits of the pressure and of both extremes end
    def pressures(self, *places):
        for i, place in enumerate(places):
            (self.extremes if i else self.now).place_pressure(self, 42 + 2 * i, EXTREMES if i else NOW, *place)

    # both with one image for each step
    def levels(self, bars, marks):
        self.add(BARS, bars)
        self.add(MARKS, marks)

    # where the digits of a comparison end, and the corners of its bar and its marks
    def comparison(self, row, actual, target, difference, bar, mark):
        model = 48 + 8 * row
        self.both(model + 6, BARS, *bar)
        self.both(model + 7, MARKS, *mark)
        self.large.place(self, model, LARGE, *actual)
        self.small.place(self, model + 2, SMALL, *target)
        self.small.place(self, model + 4, SMALL, *difference)

    def end(self, target, ceiling):
        self.add(HEAT, self.look.heat(*parts.HEAT))
        for i in range(3):
            y = parts.FIRST + parts.PITCH * i
            self.large.place(self, 72 + 3 * i, LARGE, parts.HEAT_RIGHT, y + 4)
            self.place(74 + 3 * i, HEAT, parts.HEAT_LEFT, y + 15)
        self.add(RPM, self.look.rpm(*parts.POWER))
        if self.look.torque:
            self.add(TORQUE, self.look.torque(*parts.POWER))
        self.large.place(self, 81, LARGE, parts.RPM_RIGHT, parts.BASELINE)
        self.both(83, RPM, parts.RPM, parts.BAR_TOP)
        self.large.place(self, 84, LARGE, parts.SPEED_RIGHT, parts.BASELINE)
        self.large.place(self, 86, LARGE, parts.TORQUE_RIGHT, parts.BASELINE)
        self.both(88, TORQUE if self.look.torque else RPM, parts.TORQUE, parts.BAR_TOP)
        self.add(VERDICTS, self.sayings())
        self.add(CEILINGS, self.ceilings())
        self.both(89, VERDICTS, *VERDICT_SPOT)
        self.both(90, CEILINGS, *ceiling)
        return self.save(target)
