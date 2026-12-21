# SPDX-License-Identifier: GPL-3.0-only
# Acceleration intervals, times and constant-height speed bands
from pathlib import Path

from PIL import Image

from band import Band
from draw import GRAY, WHITE
from slanted import LIGHT, MARGIN, caption, cell, flat, hairline, numerals, stripes, write
from sport_panel import Panel as SportPanel

FULL, SPLIT = Band(1010, 34), Band(676, 34)
METRIC = ((0, 100), (100, 200), (80, 120))
IMPERIAL = ((0, 60), (60, 130), (0, 160))
TIME, SPEED, RESULT = 200, 84, 46


def backdrop(band, imperial, index):
    split = band is SPLIT
    unit = "MPH" if imperial else "KM/H"
    intervals = IMPERIAL if imperial else METRIC
    names = [f"{low} – {high}" for low, high in intervals]
    if imperial:
        names[2] = "¼ MILE"
    image = Image.new("RGBA", (690 if split else 1024, 374))
    stripes(image, 8, 10)
    title = names[index] if imperial and index == 2 else names[index]+" "+unit
    caption(image, title, 112, 21, 22)
    caption(image, unit, 600 if split else 550, 206, 22)
    image.alpha_composite(band.track(), (4, 252))
    low, high = intervals[index]
    marks = [(f"{low+(high-low)*i/4:g}", i/4) for i in range(5)]
    image.alpha_composite(band.numbers(marks, 20), (4, 299))
    if not split:
        hairline(image, 664, 14, 636, 212)
        for x, name in ((880, "LAST"), (986, "BEST")):
            caption(image, name, x, 26, 18, "r")
        for i, name in enumerate(names):
            caption(image, name, 680, 82+i*60, 20, color=WHITE if i == index else GRAY)
    return flat(image, 128)


def fractions(size, color, seconds=False):
    for digit in "0123456789 ":
        image = Image.new("RGBA", (cell(size)*2 if seconds else cell(size)*2+2*MARGIN, round(size*.82)))
        if digit != " ":
            write(image, "."+digit, MARGIN-size*.04, image.height-4, size, color, "Bold")
            if seconds:
                caption(image, "S", 160, image.height-4, 34)
        yield flat(image, 32)


class Panel(SportPanel):
    def __init__(self):
        super().__init__(Path(__file__).resolve().parents[1] / "page/template.xml")

    def generate(self, target):
        for i, band in enumerate((FULL, SPLIT)):
            self.add(55600+6*i, (backdrop(band, miles, j) for miles in (False, True) for j in range(3)))
            self.add(55612+64*i, band.states())
            self.split = bool(i)
            self.place(200+i, 55600+6*i, 0, 0)
        self.split = False
        self.add(55740, numerals(TIME))
        self.add(55752, fractions(TIME, WHITE, True))
        self.add(55763, numerals(SPEED))
        for base, color in ((55775, WHITE), (55798, LIGHT)):
            self.add(base, numerals(RESULT, color))
            self.add(base+12, fractions(RESULT, color))
        self.readings()
        for i, band in enumerate((FULL, SPLIT)):
            self.split = bool(i)
            for sector in range(band.sectors):
                self.place(209+8*i+sector, 55612+64*i+8*sector, 4+band.box(sector)[0], 252)
        return self.save(target)

    def readings(self):
        for i in range(2):
            left = 8+i*cell(TIME)-MARGIN
            top = 210-self.images[55740].height
            self.place(202+i, 55751 if i else 55740, left, top)
            self.place(204+i, 55762 if i else 55752, left+cell(TIME), top)
        for i in range(3):
            self.place(206+i, 55774 if i else 55773, 534-(i+1)*cell(SPEED), 210-self.images[55763].height)
            for j, right in enumerate((880, 986)):
                model = 225+8*i+4*j
                base = 55798 if j else 55775
                top = 86+60*i-self.images[base].height
                left = right-round(1.45*cell(RESULT))-MARGIN
                for k in range(3):
                    self.place(model+k, base+(11 if k else 10), left-(1+k)*cell(RESULT), top)
                self.place(model+3, base+22, left, top)
        self.move(range(202, 206), 0, 0)
        self.move(range(206, 209), 50, 0)
