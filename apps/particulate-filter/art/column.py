# SPDX-License-Identifier: GPL-3.0-only
# the right side of the M styles: the way since the last regeneration, its average and the count; column.hpp selects
from PIL import Image, ImageDraw

from band import Band
from numbers_row import row
from slanted import RED, caption, cool, flat, hairline, write

LEFT = 690  # where it starts; beside iDrive's split screen it is not there
WIDTH = 334
BAND = Band(250, 16, sectors=6, color=cool)
SPOT = 756, 94
BANDS, MARKERS = 55070, 55120
RIGHT = 978  # of the numbers


def backdrop(miles):
    image, unit = Image.new("RGBA", (WIDTH, 374)), "MI" if miles else "KM"
    x = SPOT[0] - LEFT
    hairline(image, 742 - LEFT, 14, 712 - LEFT, 356, 90)
    caption(image, "SINCE LAST", x, 72, 20)
    image.alpha_composite(BAND.track(), (x, SPOT[1]))
    marks = ("0", "311", "621") if miles else ("0", "500", "1000")
    image.alpha_composite(BAND.numbers([(text, i / 2) for i, text in enumerate(marks)], 15), (x, 118))
    caption(image, "REGENERATION", x, 20, 17)
    hairline(image, x - 6, 158, 1004 - LEFT, 158, 60)
    slash = [(x - 5, 198), (x, 198), (x - 7, 216), (x - 12, 216)]
    ImageDraw.Draw(image).polygon(slash, RED)
    caption(image, "AVERAGE", x + 8, 214, 20)
    hairline(image, x - 18, 248, 998 - LEFT, 248, 60)
    caption(image, "COUNT", x - 20, 304, 20)
    for baseline in (74, 216):
        write(image, unit, RIGHT + 4 - LEFT, baseline, 20)
    return flat(image, 96)


# nothing, then the average's mark on each blade of the band and at its end
def markers():
    size, fine = (BAND.width + 12, BAND.height + 14), 4
    yield Image.new("RGBA", size)
    for i in range(BAND.count + 1):
        image = Image.new("RGBA", (size[0] * fine, size[1] * fine))
        x, bottom = (3 + BAND.span * i / BAND.count) * fine, size[1] * fine
        ImageDraw.Draw(image).polygon([(x + 34, 0), (x + 48, 0), (x + 14, bottom), (x, bottom)], RED)
        yield flat(image.resize(size, Image.Resampling.LANCZOS), 16)


# models: five digits, the band's sectors, its mark, four digits and five
def add_column(panel, model, base, glyphs):
    panel.add(BANDS, BAND.states())
    panel.add(MARKERS, markers())
    model = row(panel, model, base, glyphs, RIGHT, 74, "00000")
    for i in range(BAND.sectors):
        panel.place(model + i, BANDS + 8 * i, SPOT[0] + BAND.box(i)[0], SPOT[1])
    panel.place(model + BAND.sectors, MARKERS, SPOT[0] - 6, SPOT[1] - 7)
    model = row(panel, model + BAND.sectors + 1, base, glyphs, RIGHT, 216)
    return row(panel, model, base, glyphs, RIGHT, 306, "00000")
