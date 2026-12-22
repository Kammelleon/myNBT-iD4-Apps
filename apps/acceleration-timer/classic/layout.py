# SPDX-License-Identifier: GPL-3.0-only
# the speed gauge, running time and three intervals of the Classic Acceleration page
from pathlib import Path

from PIL import Image, ImageDraw, ImageFont

from classic_page import LEFT, MIDDLE, RIGHT, ClassicPage

GAUGE = (152, 185), (152, 152)
ROWS = (207, 269, 331), (254, 305, 356)
LAST, BEST = (700, 370), (870, 510)


def glyphs():
    font = ImageFont.load_default(76)
    for symbol in "0123456789- .":
        image = Image.new("RGBA", (44, 60))
        ImageDraw.Draw(image).text((22, 56), symbol, font=font, anchor="ms", fill=(252, 252, 252))
        yield image


class Panel(ClassicPage):
    def __init__(self):
        super().__init__(Path(__file__).resolve().parents[1] / "page/template.xml")

    def timer(self):
        self.add(55066, glyphs())
        for self.split, (right, baseline) in enumerate(((BEST[0], 85), (466, 142))):
            for i, offset in enumerate((149, 105, 74, 44)):
                self.place(40 + i, 55076 if i == 3 else 55077, right - offset, baseline - 56)
        self.split = False

    def speed(self):
        # leave room for three digits on every scale mark
        marks = ((-52, 33), (-53, -35), (0, -72), (53, -35), (52, 33))
        for i, (dx, dy) in enumerate(marks):
            self.word(50 + i, *((x + dx, y + dy) for x, y in GAUGE), MIDDLE, 70, colour="grey")
        self.word(55, *GAUGE, MIDDLE, 100)
        self.word(56, *((x, y + 69) for x, y in GAUGE), MIDDLE, 100, colour="grey")
        self.word(57, (152, 343), None, MIDDLE)

    def generate(self, target):
        self.add_gauge(55000, 1)
        self.gauge(31, 32, GAUGE)
        self.timer()
        for i, (full, split) in enumerate(((113, None), (237, 276), (299, 327))):
            for j, (x, beside) in enumerate(((370, 10), (567, 164))):
                self.rule(44 + 2 * i + j, (x, full), (beside, split) if split else None)
        self.speed()
        self.word(58, (482, 69), (422, 48), RIGHT, 160)
        self.word(59, (493, 69), (433, 48), LEFT, 86, colour="grey")
        self.word(60, (880, 73), (476, 130), LEFT, 32, colour="grey")
        for i, (full, split) in enumerate((LAST, BEST)):
            self.word(61 + i, (full, 149), (split, 200), RIGHT, 100, colour="grey")
        for i, (y, beside) in enumerate(zip(*ROWS)):
            self.word(63 + i, (370, y), (12, beside), LEFT, 160)
            self.word(66 + i, (LAST[0], y), (LAST[1], beside), RIGHT, 100)
            self.word(69 + i, (BEST[0], y), (BEST[1], beside), RIGHT, 100)
        return self.save(target)
