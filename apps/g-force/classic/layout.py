# SPDX-License-Identifier: GPL-3.0-only
# the ring on the left and four rows beside it; the words are in classic.hpp's order
from pathlib import Path

from PIL import Image, ImageDraw

from classic_page import LEFT, MIDDLE, RIGHT, ClassicPage
from ring import CENTER, POINT, STEP, TILE, Ring, points

RING = (230, 189), (236, 189)
# the strongest pull to each side stands at that side of the ring: left, right, top and bottom of its middle
PEAKS = ((-158, 0), RIGHT), ((158, 0), LEFT), ((0, -172), MIDDLE), ((0, 172), MIDDLE)
ROWS, NAME, VALUE, UNIT = (96, 158, 220, 282), 530, 880, 890
LINES = 430, 126  # the lines between the rows are one picture
# beside the split screen: where the names of the two axes start and their values end, in the corners above the ring
AXES = ((8, 18), (80, 55)), ((308, 18), (478, 55))


# as bright in the middle and fading at both ends as the lines of iDrive's lists
def lines():
    image = Image.new("RGBA", LINES)
    draw = ImageDraw.Draw(image)
    for x in range(LINES[0]):
        shine = min(1, 5 * min(x + 1, LINES[0] - x) / LINES[0])
        for y in range(0, LINES[1], ROWS[1] - ROWS[0]):
            draw.point((x, y), (255, 255, 255, round(96 * shine)))
            draw.point((x, y + 1), (255, 255, 255, round(36 * shine)))
    return image


class Panel(ClassicPage):
    def __init__(self):
        super().__init__(Path(__file__).resolve().parents[1] / "page/template.xml")

    def ring(self):
        ring = Ring()
        self.add(55000, [ring.scale(), *ring.states(), *points()])
        for self.split, (x, y) in enumerate(RING):
            self.place(31, 55000, x - CENTER, y - CENTER)
            for arc in range(6):
                dx, dy = ring.box(arc)[:2]
                self.place(32 + arc, 55001 + arc * 20, x - CENTER + dx, y - CENTER + dy)
            model = 38
            for row in range(-2, 3):
                for column in range(-2, 3):
                    if abs(row) + abs(column) < 4:
                        # from the middle tile's first place, eight steps before the ring's middle
                        left, top = (at + (TILE * i - TILE // 2) * STEP - POINT // 2 for at, i in ((x, column), (y, row)))
                        self.place(model, 55121, left, top)
                        model += 1
        self.split = False

    def generate(self, target):
        self.ring()
        self.add(55411, [lines()])
        self.place(59, 55411, NAME, (ROWS[0] + ROWS[1]) // 2)
        for i, y in enumerate(ROWS):
            name, value = AXES[i] if i < 2 else (None, None)
            self.word(60 + i, (NAME, y), name, LEFT, 216)
            self.word(64 + i, (VALUE, y), value, RIGHT, 72)
            self.word(68 + i, (UNIT, y), value and (value[0] + 10, value[1]), LEFT, 34, colour="grey")
        for first, colour in ((72, "grey"), (76, "orange")):
            for i, ((dx, dy), align) in enumerate(PEAKS):
                self.word(first + i, *((x + dx, y + dy) for x, y in RING), align, 72, colour=colour)
        return self.save(target)
