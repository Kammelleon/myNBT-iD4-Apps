# SPDX-License-Identifier: GPL-3.0-only
# up to six bars, which keep their place beside the split screen, and a list as in the head unit's own menus
from pathlib import Path

from PIL import Image, ImageDraw

from classic_page import LEFT, MIDDLE, RIGHT, ClassicPage

# a step is 0.1 mg per stroke; the limits and marks of readings/readings.hpp
BAR, STEPS, TOP = (54, 223), 60, 62
MOST, LEAST, MARK = 40, -50, 20
SILVER, ORANGE = ((108,) * 3, (228,) * 3, (214,) * 3), ((120, 42, 0), (235, 96, 10), (240, 110, 20))
NAMES, VALUES, UNITS = 634, 878, 888
ROWS = (41, 105, 169, 233)


def centre(i):
    return 68 + 100 * i


def height_of(steps):
    middle = BAR[1] // 2
    return middle - round((middle - 3) * steps / STEPS)


# None is a frame without a reading. The notches at both edges stand for the limits, in orange, and the marks.
def bar(steps, colours=SILVER):
    width, height = BAR
    image = Image.new("RGBA", BAR, (3, 3, 3))
    draw = ImageDraw.Draw(image)
    draw.rectangle((0, 0, width - 1, height - 1), outline=(75,) * 3)
    middle, (dark, light, edge) = height // 2, colours
    if steps:
        top, bottom = sorted((middle, height_of(steps)))
        for x in range(3, width - 3):
            part = (x - 3) / (width - 7)
            draw.line((x, top, x, bottom), tuple(round(a + (b - a) * part) for a, b in zip(dark, light)))
        draw.rectangle((3, top, width - 4, bottom), outline=edge)
    for at, colour in ((MARK, (120,) * 3), (-MARK, (120,) * 3), (MOST, (210, 74, 0)), (LEAST, (210, 74, 0))):
        y = height_of(at)
        for left in (0, width - 7):
            draw.rectangle((left, y, left + 6, y + 1), colour)
    draw.line((0, middle, width - 1, middle), ((75 if steps is None else 252),) * 3)
    return image


class Panel(ClassicPage):
    def __init__(self):
        super().__init__(Path(__file__).resolve().parents[1] / "page/template.xml")

    # the left side keeps its place beside the split screen
    def left(self, model, x, y, align, width, colour="white"):
        self.word(model, (x, y), (x, y), align, width, colour)

    def generate(self, target):
        steps = range(-STEPS, STEPS + 1)
        self.add(55000, [bar(None), *(bar(at) for at in steps), *(bar(at, ORANGE) for at in steps),
                         Image.new("RGBA", BAR)])
        for i in range(6):
            self.place(31 + i, 55000, centre(i) - BAR[0] // 2, TOP)
            self.move([31 + i], 0, 0)
            self.left(41 + i, centre(i), 30, MIDDLE, 96)
            self.left(47 + i, centre(i), 30, MIDDLE, 96, "orange")
            self.left(53 + i, centre(i), 315, MIDDLE, 96, "grey")
        self.left(59, 24, 352, LEFT, 200, "grey")
        self.left(60, 612, 352, RIGHT, 160, "grey")
        for i, y in enumerate(ROWS):
            self.rule(37 + i, (NAMES, y + 28), None)
            self.word(61 + i, (NAMES, y), None, LEFT, 200)
            self.word(65 + i, (VALUES, y), None, RIGHT, 100)
            self.word(69 + i, (UNITS, y), None, LEFT, 96, "grey")
        self.word(73, (NAMES, 315), None, LEFT, 300, "grey")
        return self.save(target)
