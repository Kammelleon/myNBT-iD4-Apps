# SPDX-License-Identifier: GPL-3.0-only
# the two dials, their unit scales and centered digits in both layouts
from pathlib import Path

from PIL import Image

from dial import BLADES, Dial
from draw import WHITE
from slanted import MARGIN, caption, cell, flat, numerals, stripes, write
from sport_panel import Panel as SportPanel

BOOST, TORQUE = Dial(344, red=40), Dial(344)
TOP, BASELINE, SIZE = 18, 214, 82
PITCH, POINT = cell(SIZE), 16


def backdrop(dial, title, labels):
    image = dial.ring()
    marks = [(label, i/(len(labels)-1)) for i, label in enumerate(labels)]
    scale = Dial(328, red=dial.red)
    image.alpha_composite(scale.numbers(marks, 20), (8, 8))
    caption(image, title, 172, 230, 22, "m")
    stripes(image, 125, 266)
    return flat(image, 128)


def glyphs():
    yield from numerals(SIZE)
    image = Image.new("RGBA", (PITCH+2*MARGIN, round(SIZE*.82)))
    write(image, ".", image.width/2-3, image.height-4, SIZE, WHITE, "Bold", anchor="m")
    yield flat(image, 24)


class Panel(SportPanel):
    def __init__(self):
        super().__init__(Path(__file__).resolve().parents[1] / "page/template.xml")

    def digit(self, model, center, dash=False):
        glyph = self.images[55068]
        self.place(model, 55078 if dash else 55079, round(center-glyph.width/2), BASELINE-glyph.height+4)

    def torque(self, center):
        for row, count in enumerate((4, 3)):
            for i in range(count):
                self.digit(49+4*row+i, center+(i+.5-count/2)*PITCH, row and i == 1)

    # each possible length has its own centered row and a narrow space for the point
    def boost(self, center):
        self.digit(56, center, True)
        model = 57
        for decimals, count in ((2, 3), (2, 4), (1, 2), (1, 3), (1, 4)):
            right = center + (count*PITCH+POINT)/2
            for i in range(count):
                self.digit(model+i, right-(i+.5)*PITCH-(POINT if i >= decimals else 0))
            self.digit(model+count, right-decimals*PITCH-POINT/2)
            model += count+1

    def generate(self, target):
        pound_feet = ("0", "74", "148", "221", "295", "369", "443", "516", "590")
        self.add(55000, [backdrop(BOOST, "BOOST BAR", ("0", "0.5", "1", "1.5", "2")),
                         backdrop(BOOST, "BOOST PSI", ("0", "7.3", "14.5", "21.8", "29")),
                         backdrop(TORQUE, "TORQUE NM", [str(i*100) for i in range(9)]),
                         backdrop(TORQUE, "TORQUE LB-FT", pound_feet)])
        self.add(55004, BOOST.states())
        self.add(55068, glyphs())
        for self.split, left, right in ((False, 112, 568), (True, 0, 346)):
            self.place(31, 55000, left, TOP)
            self.place(32, 55002, right, TOP)
            for first, x in ((33, left), (41, right)):
                for i in range(BOOST.sectors):
                    dx, dy, _, _ = BOOST.box(i)
                    self.place(first+i, 55004+i*(BLADES+2), x+dx, TOP+dy)
            self.torque(right+172)
            self.boost(left+172)
        return self.save(target)
