# SPDX-License-Identifier: GPL-3.0-only
# the temperature dials, charge air band and engine state
from pathlib import Path

from PIL import Image

from band import Band
from dial import BLADES, Dial
from draw import WHITE
from slanted import LIGHT, MARGIN, RED, caption, cell, flat, hairline, numerals, stripes, write
from sport_panel import Panel as SportPanel

DIALS = (("COOLANT", 118), ("OIL", 151), ("GEARBOX", 121))
RING = Dial(230, sectors=6)
AIR = Band(250, 13, red=17, sectors=4)
STATES = BLADES + 2


def backdrop(width, pitch, unit):
    image = Image.new("RGBA", (width, 374))
    stripes(image, 8, 10)
    labels = (40, 80, 120, 160) if unit == "°C" else (104, 176, 248, 320)
    for i, (name, red) in enumerate(DIALS):
        dial = Dial(230, red=round((red - 40) * RING.count / 120), sectors=6)
        left = i * pitch
        image.alpha_composite(dial.ring(), (left, 64))
        image.alpha_composite(dial.numbers([(str(n), k/3) for k, n in enumerate(labels)], 16), (left, 64))
        caption(image, unit, left+115, 224, 18, "m")
        caption(image, name, left+115, 302, 22, "m")
    if width == 690:
        caption(image, "CHARGE AIR", 16, 354, 20)
        write(image, unit, 219, 354, 22)
        caption(image, "ENGINE", 348, 354, 20)
    else:
        hairline(image, 742, 20, 720, 350, 90)
        caption(image, "CHARGE AIR", 764, 74, 22)
        write(image, unit, 940, 140, 24)
        image.alpha_composite(AIR.track(), (756, 162))
        air = (0, 30, 60, 90) if unit == "°C" else (32, 86, 140, 194)
        image.alpha_composite(AIR.numbers([(str(n), i/3) for i, n in enumerate(air)], 16), (756, 179))
        caption(image, "ENGINE", 764, 262, 22)
    return flat(image, 128)


def symbol(text, width, size, color=WHITE):
    image = Image.new("RGBA", (width, size))
    write(image, text, 2, size-4, size, color, "Bold")
    return flat(image)


class Panel(SportPanel):
    def __init__(self):
        super().__init__(Path(__file__).resolve().parents[1] / "page/template.xml")

    def sectors(self, model, base, shape, x, y):
        for i in range(shape.sectors):
            left, top, _, _ = shape.box(i)
            self.place(model+i, base+i*STATES, x+left, y+top)

    def digits(self, model, base, size, right, baseline):
        for i in range(3):
            left = right - cell(size)*(i+1) - MARGIN
            self.place(model+i, base+(11 if i else 10), left, baseline-self.images[base].height+4)

    def dials(self, pitch):
        for i in range(3):
            self.sectors(202+6*i, 55004, RING, i*pitch, 64)
            for row, count in enumerate((3, 2)):
                for j in range(count):
                    left = round(115 + i*pitch + (j-count/2)*cell(60)) - MARGIN
                    glyph = 55094 if not row and j == 1 else 55095
                    self.place(220+5*i+3*row+j, glyph, left, 200-self.images[55084].height)

    def generate(self, target):
        for base, width, pitch in ((55000, 1024, 240), (55002, 690, 230)):
            self.add(base, (backdrop(width, pitch, unit) for unit in ("°C", "°F")))
        self.add(55004, RING.states())
        self.add(55052, AIR.states())
        for base, size in ((55084, 60), (55120, 76), (55144, 38)):
            self.add(base, numerals(size))
            self.add(base+12, numerals(size, RED))
        self.add(55108, numerals(60, LIGHT))
        self.add(55168, (symbol(t, 232, 52, RED if t == "TOO HOT" else WHITE)
                         for t in ("−", "WARMING", "READY", "TOO HOT")))
        self.place(200, 55000, 0, 0)
        self.split = True
        self.place(201, 55002, 0, 0)
        self.dials(230)
        self.digits(242, 55144, 38, 210, 354)
        self.place(245, 55168, 440, 306)
        self.split = False
        self.dials(240)
        self.sectors(235, 55052, AIR, 756, 162)
        self.digits(239, 55120, 76, 930, 140)
        self.place(245, 55168, 762, 270)
        return self.save(target)
