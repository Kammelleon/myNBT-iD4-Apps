# SPDX-License-Identifier: GPL-3.0-only
# the two dials, their unit scales and centered digits in both layouts
from pathlib import Path

from art import backdrop, glyphs
from dial import BLADES, Dial
from slanted import cell
from sport_panel import Panel as SportPanel


class Panel(SportPanel):
    def __init__(self):
        super().__init__(Path(__file__).resolve().parents[1] / "page/template.xml")

    def number(self, first, base, center, baseline, pitch, point):
        glyph = self.images[base]
        width = glyph.width-pitch//2+point
        for i in range(4):
            x = center+(i-1.5)*pitch-width/2
            self.place(first+i, base+11, round(x), baseline-glyph.height+4)
        # the outer digits of an odd torque reading use half-cell padding in the four-cell row
        for slot, i in enumerate(range(3) if point else (1,)):
            x = center+(i-1)*pitch-width/2
            offset = 32 if point else 10
            self.place(first+4+slot, base+(offset if i == 1 else 11), round(x), baseline-glyph.height+4)

    def layout(self, first, base, diameter, sectors, left, right, top, size, point, baseline):
        boost = Dial(diameter, red=sectors*5, sectors=sectors)
        torque = Dial(diameter, sectors=sectors)
        pound_feet = ("0", "74", "148", "221", "295", "369", "443", "516", "590")
        self.add(base, [backdrop(boost, "BOOST BAR", ("0", "0.5", "1", "1.5", "2")),
                        backdrop(boost, "BOOST PSI", ("0", "7.3", "14.5", "21.8", "29")),
                        backdrop(torque, "TORQUE NM", [str(i*100) for i in range(9)]),
                        backdrop(torque, "TORQUE LB-FT", pound_feet)])
        self.add(base+4, boost.states())
        digits = base+4+sectors*(BLADES+2)
        self.add(digits, glyphs(size, point))
        self.place(first, base, left, top)
        self.place(first+1, base+2, right, top)
        for start, x in ((first+2, left), (first+2+sectors, right)):
            for i in range(sectors):
                dx, dy, _, _ = boost.box(i)
                self.place(start+i, base+4+i*(BLADES+2), x+dx, top+dy)
        numbers = first+2+2*sectors
        self.number(numbers, digits, right+boost.center, baseline, cell(size), 0)
        self.number(numbers+5, digits, left+boost.center, baseline, cell(size), point)

    def generate(self, target):
        self.layout(31, 55000, 344, 8, 112, 568, 18, 82, 16, 214)
        self.split = True
        self.layout(61, 55120, 250, 8, 3, 263, 62, 54, 10, 206)
        return self.save(target)
