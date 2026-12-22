# SPDX-License-Identifier: GPL-3.0-only
# intervals, times and constant-height speed bands

from PIL import Image

from band import Band
from draw import GRAY, WHITE
from slanted import MARGIN, caption, cell, flat, hairline, stripes, write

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
